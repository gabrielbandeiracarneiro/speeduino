/**
 * port_entry.cpp - Pontos de entrada C para o setup()/loop() do Speeduino.
 *
 * O main.c do CubeIDE e C puro e nao pode chamar funcoes C++ com name
 * mangling. Estes wrappers expoe speeduino_setup()/speeduino_loop() com
 * linkagem C, chamados pelos blocos USER CODE do main.c (apos os
 * MX_*_Init() e dentro do while(1)).
 *
 * Arduino.h entra primeiro porque speeduino.h nao e auto-contido: usa
 * byte/uint16_t pressupondo que ja foram definidos (convencao do
 * Speeduino, em que speeduino.h vem depois de globals.h/Arduino.h).
 */
#include "stm32_core.h"
#include "speeduino.h"
#include "board_watchdog.h"

extern "C" {

void speeduino_setup(void) {
  setup();   // initialiseAll(): board, timers, storage/tune, sensores...
  // IWDG so inicia depois do setup: o primeiro boot pode formatar a EEPROM
  // SPI por ~10 s (initBoard -> EEPROM.begin). Saidas ja estao seguras.
  board_watchdog_start();
}

void speeduino_loop(void) {
  board_watchdog_kick();   // alimenta o IWDG a cada iteracao do loop
  loop();                  // loop principal do motor (sync, fuel/ign, auxiliares...)
}

} /* extern "C" */
