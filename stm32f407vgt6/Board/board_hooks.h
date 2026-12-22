/**
 * board_hooks.h - Prototipos dos hooks chamados pelas ISRs.
 *
 * Linkagem C (extern "C"): a aplicacao deve incluir este header e fornecer
 * definicoes fortes; board_irq.cpp fornece defaults fracos.
 */
#ifndef BOARD_HOOKS_H
#define BOARD_HOOKS_H

#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

/* ts = timestamp em us (TIM2->CNT para EXTI; TIM1->CCR1 para captura VSS). */
void board_on_crank(uint32_t ts);
void board_on_cam(uint32_t ts);
void board_on_flex(uint32_t ts);
void board_on_vss(uint32_t ts);

/* ch = canal do comparador (1..4). */
void board_on_fuel_compare(uint8_t ch);
void board_on_ign_compare(uint8_t ch);

void board_on_idle_compare(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_HOOKS_H */
