/**
 * board_irq.cpp - Handlers de interrupcao (CMSIS direto, sem HAL).
 *
 * Este arquivo e o DONO dos handlers abaixo; as definicoes duplicadas em
 * Core/Src/stm32f4xx_it.c foram removidas. Prioridades NVIC (grupo 4 bits,
 * ja configuradas pelo CubeMX): TIM3_IC(crank)=0, EXTI1(cam)=1, TIM5(ign)=2,
 * TIM2(inj)=3, EXTI4(flex)=5, TIM1_CC(VSS)=5, TIM3_OC(idle)=6.
 *
 * Sem __DSB(): EXTI->PR e rc_w1 (escrever 1 limpa); TIMx->SR tem os flags
 * CCxIF como rc_w0 (escrever 0 limpa, por isso a escrita SR = ~flag). O
 * efeito na linha de interrupcao e imediato; TIM3->CCR1 e leitura volatile
 * de registrador de hardware, nao reordenada pelo compilador.
 * Nenhuma barreira e necessaria neste caminho.
 */
#include "stm32f4xx.h"
#include "board_hooks.h"

/* ------------------------------------------------------------------ */
/* Hooks: defaults fracos. A aplicacao sobrescreve com simbolos fortes */
/* (incluir board_hooks.h para garantir a linkagem C).                 */
/* ------------------------------------------------------------------ */
extern "C" {

__attribute__((weak)) void board_on_crank(uint32_t ts) {
  (void)ts;
}

__attribute__((weak)) void board_on_cam(uint32_t ts) {
  (void)ts;
}

__attribute__((weak)) void board_on_flex(uint32_t ts) {
  (void)ts;
}

__attribute__((weak)) void board_on_vss(uint32_t ts) {
  (void)ts;
}

__attribute__((weak)) void board_on_fuel_compare(uint8_t ch) {
  (void)ch;
}

__attribute__((weak)) void board_on_ign_compare(uint8_t ch) {
  (void)ch;
}

__attribute__((weak)) void board_on_idle_compare(void) {
}

} /* extern "C" */

/* ------------------------------------------------------------------ */
/* EXTI: cam (linha 1), flex (linha 4)                                 */
/* Crank agora usa TIM3_CH1 Input Capture (PA6) em vez de EXTI0.       */
/* TIMESTAMP PRIMEIRO: TIM3->CCR1 lido como primeira instrucao, antes  */
/* de limpar o flag ou chamar o hook.                                  */
/* ------------------------------------------------------------------ */
extern "C" void EXTI1_IRQHandler() {
  const uint32_t ts = TIM2->CNT;
  EXTI->PR = 1u << 1;
  board_on_cam(ts);
}

extern "C" void EXTI4_IRQHandler() {
  const uint32_t ts = TIM2->CNT;
  EXTI->PR = 1u << 4;
  board_on_flex(ts);
}

/* ------------------------------------------------------------------ */
/* TIM3: CH1 Input Capture para CRANK (prioridade 0).                  */
/* ts = valor capturado em CCR1 (timestamp do bordo lido antes da      */
/* limpeza do flag; a limpeza de SR nao altera CCR1).                  */
/* ------------------------------------------------------------------ */
extern "C" void TIM3_IRQHandler() {
  const uint32_t trig = TIM3->SR & TIM3->DIER;
  if (trig & TIM_SR_CC1IF) {
    const uint32_t ts = TIM3->CCR1;
    TIM3->SR = ~TIM_SR_CC1IF;
    board_on_crank(ts);
  }
}

/* ------------------------------------------------------------------ */
/* Timers em modo Output Compare No Output / Input Capture.            */
/*                                                                    */
/* Em TIMx_SR os flags CC1IF..CC4IF ocupam os bits 1..4, exatamente as */
/* posicoes dos bits de habilitacao CC1IE..CC4IE em TIMx_DIER. Logo,   */
/* SR & DIER mantem apenas flags de canais com interrupcao enabled;    */
/* limpar um flag de canal desabilitado nao aconteceria de qualquer    */
/* forma, mas a mascara torna a intencao explicita.                   */
/* Limpeza: escrever ~flag em SR (rc_w0) limpa somente aquele bit.     */
/* ------------------------------------------------------------------ */

/* TIM2: comparadores de injecao CH1..CH4 (prioridade 3). */
extern "C" void TIM2_IRQHandler() {
  const uint32_t trig = TIM2->SR & TIM2->DIER;
  if (trig & TIM_SR_CC1IF) {
    TIM2->SR = ~TIM_SR_CC1IF;
    board_on_fuel_compare(1);
  }
  if (trig & TIM_SR_CC2IF) {
    TIM2->SR = ~TIM_SR_CC2IF;
    board_on_fuel_compare(2);
  }
  if (trig & TIM_SR_CC3IF) {
    TIM2->SR = ~TIM_SR_CC3IF;
    board_on_fuel_compare(3);
  }
  if (trig & TIM_SR_CC4IF) {
    TIM2->SR = ~TIM_SR_CC4IF;
    board_on_fuel_compare(4);
  }
}

/* TIM5: comparadores de ignicao CH1..CH4, apenas CH1/CH2 em uso
 * (prioridade 2). */
extern "C" void TIM5_IRQHandler() {
  const uint32_t trig = TIM5->SR & TIM5->DIER;
  if (trig & TIM_SR_CC1IF) {
    TIM5->SR = ~TIM_SR_CC1IF;
    board_on_ign_compare(1);
  }
  if (trig & TIM_SR_CC2IF) {
    TIM5->SR = ~TIM_SR_CC2IF;
    board_on_ign_compare(2);
  }
  if (trig & TIM_SR_CC3IF) {
    TIM5->SR = ~TIM_SR_CC3IF;
    board_on_ign_compare(3);
  }
  if (trig & TIM_SR_CC4IF) {
    TIM5->SR = ~TIM_SR_CC4IF;
    board_on_ign_compare(4);
  }
}

/* TIM1: captura de entrada CH1 em PA8 (VSS), prioridade 5.
 * ts = valor capturado em CCR1 (timestamp do bordo lido antes da limpeza
 * do flag; a limpeza de SR nao altera CCR1). */
extern "C" void TIM1_CC_IRQHandler() {
  const uint32_t trig = TIM1->SR & TIM1->DIER;
  if (trig & TIM_SR_CC1IF) {
    const uint32_t ts = TIM1->CCR1;
    TIM1->SR = ~TIM_SR_CC1IF;
    board_on_vss(ts);
  }
}