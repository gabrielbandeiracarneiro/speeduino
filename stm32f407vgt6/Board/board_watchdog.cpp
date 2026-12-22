/**
 * board_watchdog.cpp - IWDG + supervisor de saidas de seguranca.
 *
 * IWDG: LSI (~32 kHz), prescaler /64, reload 500 => ~1 s nominal.
 *       Iniciado depois do setup (o primeiro boot formata a EEPROM SPI).
 *       Alimentado em speeduino_loop().
 *
 * Supervisor: SysTick (1 ms) incrementa g_msTicks. Se o loop principal
 * ficar mais de BOARD_WATCHDOG_SAFE_OFF_MS sem chamar board_watchdog_kick(),
 * as interrupcoes de crank/cam/flex/injecao/ignicao/lenta/VSS sao
 * desabilitadas e todas as saidas vao para o nivel inativo. O IWDG entao
 * reinicia o MCU no timeout.
 *
 * Estado seguro no boot: main() chama board_watchdog_safe_outputs_early()
 * antes de HAL_Init(), garantindo nivel baixo em injetores/bobinas logo
 * apos qualquer reset (inclusive reset por watchdog).
 */
#include "board_watchdog.h"
#include "board_gpio.h"

namespace {

volatile uint32_t g_msTicks = 0u;
volatile uint32_t g_lastKickMs = 0u;
volatile bool g_wdgStarted = false;
volatile bool g_wdgTripped = false;

/* Configura os pinos de `mask` como saida push-pull, sem alterar o nivel
 * (o ODR ja foi definido via BSRR antes de chamar esta funcao). */
inline void gpio_make_output(GPIO_TypeDef* port, uint32_t mask) {
  uint32_t moderClear = 0u;
  uint32_t moderSet = 0u;
  for (uint32_t b = 0u; b < 16u; ++b) {
    const uint32_t bit = 1u << b;
    if ((mask & bit) != 0u) {
      moderClear |= 3u << (2u * b);
      moderSet |= 1u << (2u * b);   // 01 = saida
    }
  }
  port->OTYPER &= ~mask;            // push-pull
  port->PUPDR &= ~moderClear;       // sem pull (reset = 00)
  port->MODER = (port->MODER & ~moderClear) | moderSet;
}

} // namespace

extern "C" void board_watchdog_safe_outputs_early(void) {
  /* Clocks dos GPIOs A..E: no reset estao desligados. */
  RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |
                  RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN |
                  RCC_AHB1ENR_GPIOEEN;
  (void)RCC->AHB1ENR;
  __DSB();

  /* Primeiro grava o nivel inativo nos latches (BSRR), depois habilita a
   * saida: evita pulso ativo ao trocar MODER para output. */
  board_outputs_safe();

  gpio_make_output(GPIOA, BOARD_MASK_LED | BOARD_MASK_FLASH_CS);
  gpio_make_output(GPIOB, BOARD_MASK_IGN2);
  gpio_make_output(GPIOC, BOARD_MASK_AC_COMP | BOARD_MASK_RELAY1 | BOARD_MASK_TACH);
  gpio_make_output(GPIOD, BOARD_MASK_INJ_ALL | BOARD_MASK_IGN1 | BOARD_MASK_RELAY2);
  gpio_make_output(GPIOE, BOARD_MASK_IDLE_EN | BOARD_MASK_IDLE_STEP |
                          BOARD_MASK_IDLE_DIR | BOARD_MASK_PUMP |
                          BOARD_MASK_FAN | BOARD_MASK_RELAY3);
  __DSB();
}

extern "C" void board_watchdog_safe_outputs(void) {
  /* 1) Impede que qualquer ISR volte a acionar injetores/bobinas. */
  NVIC_DisableIRQ(EXTI0_IRQn);
  NVIC_DisableIRQ(EXTI1_IRQn);
  NVIC_DisableIRQ(EXTI4_IRQn);
  NVIC_DisableIRQ(TIM1_CC_IRQn);
  NVIC_DisableIRQ(TIM2_IRQn);
  NVIC_DisableIRQ(TIM5_IRQn);
  NVIC_DisableIRQ(TIM3_IRQn);

  TIM2->DIER = 0u;
  TIM5->DIER = 0u;
  TIM3->DIER = 0u;
  TIM1->DIER &= ~TIM_DIER_CC1IE;

  /* Flags CCxIF sao rc_w0: escrever 0 limpa. */
  TIM2->SR = 0u;
  TIM5->SR = 0u;
  TIM3->SR = 0u;
  TIM1->SR = 0u;

  /* 2) Todas as saidas para o nivel inativo (injetores, bobinas, bomba,
   *    lenta, ventoinha, compressor, reles). */
  board_outputs_safe();
}

extern "C" void board_watchdog_start(void) {
  if (g_wdgStarted) {
    return;
  }

  /* Permite congelar o IWDG quando o core esta parado no debugger. */
  DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;

  /* LSI ~32 kHz: /64 = 500 Hz (2 ms/tick); 500 ticks = 1 s nominal. */
  IWDG->KR = 0x5555u;   /* desbloqueia PR/RLR */
  IWDG->PR = 4u;        /* 4 => /64 */
  IWDG->RLR = 500u;     /* 1 s nominal */
  while ((IWDG->SR & (IWDG_SR_PVU | IWDG_SR_RVU)) != 0u) {
    /* aguarda atualizacao dos registradores */
  }

  g_msTicks = 0u;
  g_lastKickMs = 0u;
  g_wdgTripped = false;

  IWDG->KR = 0xAAAAu;   /* recarrega o contador */
  IWDG->KR = 0xCCCCu;   /* inicia o watchdog (nao pode ser parado) */
  g_wdgStarted = true;
}

extern "C" void board_watchdog_kick(void) {
  if ((!g_wdgStarted) || g_wdgTripped) {
    return;
  }
  IWDG->KR = 0xAAAAu;
  g_lastKickMs = g_msTicks;
}

extern "C" void board_watchdog_tick_1ms(void) {
  ++g_msTicks;

  if ((!g_wdgStarted) || g_wdgTripped) {
    return;
  }

  if ((uint32_t)(g_msTicks - g_lastKickMs) >= BOARD_WATCHDOG_SAFE_OFF_MS) {
    /* Loop principal travou: corta injecao/ignicao imediatamente. O IWDG
     * nao e mais alimentado e reinicia o MCU no timeout (~1 s). */
    g_wdgTripped = true;
    board_watchdog_safe_outputs();
  }
}
