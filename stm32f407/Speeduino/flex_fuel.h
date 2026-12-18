#ifndef FLEX_FUEL_H
#define FLEX_FUEL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "globals.h"

/* ============================================================================
 * Flex Fuel Sensor Interface - GM Continental
 * ============================================================================ */

// Inicialização (chamar em initBoard)
void flexFuel_Init(void);

// Processamento 1Hz (chamar no timer 1Hz handler)
void flexFuel_Process1Hz(void);

// Handler de interrupção EXTI4
void FLEX_FUEL_EXTI_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* FLEX_FUEL_H */