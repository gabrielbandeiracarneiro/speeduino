/**
 * board_time.h - Relogio livre de 1 us.
 *
 * TIM2: contador de 32 bits, 1 us/tick (clock de timer APB1 = 84 MHz,
 * prescaler 83 -> 1 MHz). TIM1/TIM3/TIM5 tambem a 1 MHz.
 * Wrap em ~2^32 us (~71,6 min).
 */
#ifndef BOARD_TIME_H
#define BOARD_TIME_H

#include <cstdint>
#include "stm32f4xx.h"

static inline __attribute__((always_inline)) uint32_t time_us() {
  return TIM2->CNT;
}

#endif /* BOARD_TIME_H */
