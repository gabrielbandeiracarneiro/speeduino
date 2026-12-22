/**
 * board_f407_speeduino.cpp - Integracao board Speeduino <-> hardware Fixo.
 *
 * - initBoard(): liga o SysTick a 1 ms para o oneMSInterval() do Speeduino
 *   (o HAL usa TIM6 como timebase, logo o SysTick esta livre). Os GPIO/TIM
 *   ja sao configurados pelos MX_*_Init() do CubeMX; nada e reconfigurado.
 * - Glue: os hooks board_on_fuel_compare / board_on_ign_compare /
 *   board_on_idle_compare (definidos fracos em Board/board_irq.cpp) sao
 *   sobrescritos aqui para despachar as ISR do scheduler / idle do Speeduino.
 *  Os pinos de saida (injecao/ignicao) sao comutados pela camada Board/
 *   (inj_on/off, ign_on/off) dentro dessas ISR.
 * - doSystemReset() / jumpToBootloader() via CMSIS (sem HAL).
 *
 * freeRam() fica no shim (compat/Arduino.cpp) para nao duplicar simbolo.
 */
#include "board_f407_speeduino.h"
#include "globals.h"
#include "scheduler.h"
#include "idle.h"
#include "board_hooks.h"
#include "comms_secondary.h"   // pSecondarySerial
#include "SerialUSBCDC.h"      // UsbCdc (stream USB CDC)
#include "board_watchdog.h"

/* ------------------------------------------------------------------ */
/* Emulacao de EEPROM: W25Q16 em SPI1 (CS=PA15).                        */
/* O objeto e construido na init estatica, mas o construtor NAO toca    */
/* hardware: o begin() e adiado ate o primeiro read() ou ate a chamada  */
/* explicita em initBoard() abaixo (que roda depois do MX_SPI1_Init).   */
/* Config identica a board oficial BlackF407 (W25Q16 de 2 MB):         */
/* 255 setores x 4 KB a partir de 0x100000 => 7905 bytes emulados.     */
/* ------------------------------------------------------------------ */
SPIClass SPI_for_flash;   // pinos do SPI1 fixos pelo CubeMX (PB3/PB4/PB5)
EEPROM_Emulation_Config EmulatedEEPROMMconfig{255UL, 4096UL, 31, 0x00100000UL};
Flash_SPI_Config SPIconfig{USE_SPI_EEPROM, SPI_for_flash};
SPI_EEPROM_Class EEPROM(EmulatedEEPROMMconfig, SPIconfig);

/* ------------------------------------------------------------------ */
/* initBoard                                                            */
/* ------------------------------------------------------------------ */
void initBoard(void) {
  // SysTick a 1 ms: tick de baixa frequencia (contadores de loop, tacho,
  // overdwell, bomba, flex). Prioridade baixa (SysTick = 15 no NVIC).
  SysTick->LOAD = (SystemCoreClock / 1000UL) - 1UL;
  SysTick->VAL  = 0;
  NVIC_SetPriority(SysTick_IRQn, 15);
  NVIC_ClearPendingIRQ(SysTick_IRQn);
  NVIC_EnableIRQ(SysTick_IRQn);
  SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk   // clock do processador
                | SysTick_CTRL_TICKINT_Msk     // habilita a interrupcao
                | SysTick_CTRL_ENABLE_Msk;     // liga

  // ADC1 + DMA2 Stream0 (scan continuo A0..A8, sem IRQ de DMA).
  // MX_ADC1_Init()/MX_DMA_Init() ja rodaram antes de speeduino_setup().
  board_adc_start();

  // NVIC das ISR bare-metal do Speeduino (handlers em Board/board_irq.cpp).
  // Habilitados aqui para funcionar INDEPENDENTE do CubeMX: se o usuario
  // desmarcar estes NVIC na aba NVIC do CubeMX (para nao regenerar os
  // handlers em stm32f4xx_it.c), o initBoard() ainda os liga em runtime.
  // Prioridades conforme o .ioc (grupo de preempcao de 4 bits).
  NVIC_SetPriority(EXTI0_IRQn,   0); NVIC_EnableIRQ(EXTI0_IRQn);   // crank
  NVIC_SetPriority(EXTI1_IRQn,   1); NVIC_EnableIRQ(EXTI1_IRQn);   // cam
  NVIC_SetPriority(TIM5_IRQn,    2); NVIC_EnableIRQ(TIM5_IRQn);    // ignicao
  NVIC_SetPriority(TIM2_IRQn,    3); NVIC_EnableIRQ(TIM2_IRQn);    // injecao
  NVIC_SetPriority(EXTI4_IRQn,   5); NVIC_EnableIRQ(EXTI4_IRQn);   // flex
  NVIC_SetPriority(TIM1_CC_IRQn, 5); NVIC_EnableIRQ(TIM1_CC_IRQn); // captura VSS
  NVIC_SetPriority(TIM3_IRQn,    6); NVIC_EnableIRQ(TIM3_IRQn);    // passo lenta

  // TIM2 ja corre (relogio de micros); TIM3/TIM5 sao habilitados sob
  // demanda pelos FUEL/IGN/IDLE_TIMER_ENABLE() do scheduler.

  // Traza a emulacao de EEPROM (W25Q16/SPI1, CS=PA15). No primeiro boot
  // com flash vieram em branco, a biblioteca formata a regiao de
  // emulacao (~10 s); boots seguintes sao rapidos. Sem flash presente,
  // o Speeduino segue sem tune gravada (_EmulatedEEPROMAvailable=false).
  EEPROM.begin(SPI_for_flash, (uint8_t)USE_SPI_EEPROM);

  // Serial secundaria = USB CDC (TunerStudio via USB nativo PA11/PA12).
  // pSecondarySerial (Stream*) aponta para UsbCdc; a comms_secondary a usa
  // quando configPage9.enable_secondarySerial == 1.
  pSecondarySerial = &UsbCdc;
}

/* ------------------------------------------------------------------ */
/* Reset / bootloader (CMSIS puro)                                      */
/* ------------------------------------------------------------------ */
void doSystemReset(void) {
  board_watchdog_safe_outputs();
  __disable_irq();
  NVIC_SystemReset();
  while (1) { /* nao retorna */ }
}

void jumpToBootloader(void) {
  // System memory (bootloader ROM) comeca em 0x1FFF0000 na STM32F4.
  const uint32_t boot_addr = 0x1FFF0000UL;
  board_watchdog_safe_outputs();
  __disable_irq();
  SysTick->CTRL = 0;                 // desliga tick
  // Limpa fontes pendentes que impedissem o bootstrap do bootloader.
  for (int i = 0; i < 8; ++i) {
    NVIC_ClearPendingIRQ((IRQn_Type)i);
    NVIC_DisableIRQ((IRQn_Type)i);
  }
  SCB->VTOR = boot_addr;
  const uint32_t boot_msp = *(volatile uint32_t *)boot_addr;
  const uint32_t boot_rst = *(volatile uint32_t *)(boot_addr + 4UL);
  __set_MSP(boot_msp);
  __DSB();
  __ISB();
  ((void (*)(void))boot_rst)();
  while (1) { /* nao retorna */ }
}

/* ------------------------------------------------------------------ */
/* Glue: hooks de compare -> ISR do scheduler / idle do Speeduino.      */
/* Chamados pelos handlers de TIM2/TIM5/TIM3 em Board/board_irq.cpp.    */
/* ------------------------------------------------------------------ */
extern "C" {

void board_on_fuel_compare(uint8_t ch) {
  switch (ch) {
    case 1: fuelSchedule1Interrupt(); break;
    case 2: fuelSchedule2Interrupt(); break;
    case 3: fuelSchedule3Interrupt(); break;
    case 4: fuelSchedule4Interrupt(); break;
    default: break;
  }
}

void board_on_ign_compare(uint8_t ch) {
  switch (ch) {
    case 1: ignitionSchedule1Interrupt(); break;
    case 2: ignitionSchedule2Interrupt(); break;
    default: break;
  }
}

void board_on_idle_compare(void) {
  idleInterrupt();
}

} /* extern "C" */
