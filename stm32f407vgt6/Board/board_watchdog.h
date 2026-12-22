/**
 * board_watchdog.h - IWDG + supervisor de saidas de seguranca.
 *
 * Objetivo: se o firmware travar (loop principal ou ISR), o IWDG reinicia
 * o STM32F407. Antes do reset, um supervisor de 1 ms corta injetores e
 * bobinas de ignicao para evitar calco hidraulico e queima de bobina.
 *
 * IMPORTANTE (hardware): o reset do MCU coloca os GPIO em alta impedancia
 * antes de main() rodar. Para seguranca absoluta, os sinais de gate dos
 * injetores (PD12..PD15) e das bobinas (PD7/PB9) devem ter pull-down
 * externo (ex.: 10k) no driver. O firmware faz o corte por software o mais
 * cedo possivel e tambem no supervisor, mas nao substitui o pull-down.
 */
#ifndef BOARD_WATCHDOG_H
#define BOARD_WATCHDOG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Timeout nominal do IWDG: 1 s (LSI ~32 kHz; faixa tipica 0,68..1,88 s
 * considerando a tolerancia do LSI). */
#define BOARD_WATCHDOG_TIMEOUT_MS 1000u

/* Se o loop principal nao "alimentar" o watchdog por este tempo, injecao
 * e ignicao sao cortadas imediatamente (sem esperar o reset do IWDG). */
#define BOARD_WATCHDOG_SAFE_OFF_MS 250u

/* Estado seguro executado no inicio de main(), antes de HAL_Init():
 * habilita os clocks GPIO, forca saidas inativas e configura os pinos
 * criticos como saida. Deve ser a primeira chamada de main(). */
void board_watchdog_safe_outputs_early(void);

/* Corte de emergencia: desabilita as interrupcoes de crank/cam/flex,
 * injecao, ignicao, lenta e VSS e forca todas as saidas para o nivel
 * inativo. Nao retorna o sistema ao funcionamento: o IWDG reinicia. */
void board_watchdog_safe_outputs(void);

/* Inicia o IWDG (nao pode ser parado). Chamar depois que a inicializacao
 * longa terminou (o primeiro boot formata a EEPROM SPI por ~10 s). */
void board_watchdog_start(void);

/* Alimenta o IWDG e marca progresso do loop principal. Chamar uma vez por
 * iteracao de speeduino_loop(). */
void board_watchdog_kick(void);

/* Chamado a cada 1 ms pelo SysTick_Handler. Implementa o supervisor que
 * corta injecao/ignicao apos BOARD_WATCHDOG_SAFE_OFF_MS sem progresso. */
void board_watchdog_tick_1ms(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_WATCHDOG_H */
