/**
 * board_exti.h - Troca de borda das linhas EXTI em runtime.
 *
 * O Speeduino troca a borda de crank/cam/flex conforme a tune. Usa apenas
 * EXTI->RTSR/EXTI->FTSR; o mapeamento linha->porta (SYSCFG) e feito uma
 * unica vez pelo MX_GPIO_Init e nunca e tocado aqui.
 */
#ifndef BOARD_EXTI_H
#define BOARD_EXTI_H

#include <cstdint>
#include "stm32f4xx.h"
#include "board_pins.h"

/* line: 0 (crank), 1 (cam) ou 4 (flex). Outras linhas sao ignoradas. */
static inline __attribute__((always_inline)) void board_exti_set_edge(uint8_t line,
                                                                      bool rising,
                                                                      bool falling) {
  if (line > BOARD_EXTI_LINE_FLEX) {
    return;
  }
  const uint32_t line_mask = 1u << line;

  uint32_t rtsr = EXTI->RTSR;
  uint32_t ftsr = EXTI->FTSR;
  if (rising) {
    rtsr |= line_mask;
  } else {
    rtsr &= ~line_mask;
  }
  if (falling) {
    ftsr |= line_mask;
  } else {
    ftsr &= ~line_mask;
  }
  EXTI->RTSR = rtsr;
  EXTI->FTSR = ftsr;
}

#endif /* BOARD_EXTI_H */
