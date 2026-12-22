/**
 * board_gpio.h - Escrita/leitura de GPIO via CMSIS apenas.
 *
 * Regras: saida somente por BSRR (uma escrita de 32 bits: set = mascara,
 * reset = mascara << 16); nunca read-modify-write em ODR. Polaridade
 * resolvida em tempo de compilacao pelos #define de board_pins.h.
 * Tudo static inline + always_inline; sem HAL, sem heap, sem float.
 */
#ifndef BOARD_GPIO_H
#define BOARD_GPIO_H

#include "board_pins.h"

/* Palavras BSRR para nivel ativo/inativo; com argumentos constantes o
 * compilador resolve em tempo de compilacao (sem custo em runtime). */
static constexpr uint32_t board_bsrr_active(uint32_t mask, int active_high) {
  return active_high ? mask : (mask << 16);
}

static constexpr uint32_t board_bsrr_inactive(uint32_t mask, int active_high) {
  return active_high ? (mask << 16) : mask;
}

/* ------------------------------------------------------------------ */
/* Injetores (GPIOD, PD12..PD15 contiguos): n = 1..4                   */
/* mask = 1u << (11 + n); uma unica escrita BSRR.                      */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void inj_on(uint8_t n) {
  BOARD_PORT_INJ->BSRR =
      board_bsrr_active(1u << (11 + n), BOARD_INJ_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void inj_off(uint8_t n) {
  BOARD_PORT_INJ->BSRR =
      board_bsrr_inactive(1u << (11 + n), BOARD_INJ_ACTIVE_HIGH);
}

/* ------------------------------------------------------------------ */
/* Ignicao: n = 1 (PD7) ou n = 2 (PB9)                                 */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void ign_on(uint8_t n) {
  if (n == 1) {
    BOARD_PORT_IGN1->BSRR = board_bsrr_active(BOARD_MASK_IGN1, BOARD_IGN_ACTIVE_HIGH);
  } else {
    BOARD_PORT_IGN2->BSRR = board_bsrr_active(BOARD_MASK_IGN2, BOARD_IGN_ACTIVE_HIGH);
  }
}

static inline __attribute__((always_inline)) void ign_off(uint8_t n) {
  if (n == 1) {
    BOARD_PORT_IGN1->BSRR = board_bsrr_inactive(BOARD_MASK_IGN1, BOARD_IGN_ACTIVE_HIGH);
  } else {
    BOARD_PORT_IGN2->BSRR = board_bsrr_inactive(BOARD_MASK_IGN2, BOARD_IGN_ACTIVE_HIGH);
  }
}

/* Toggle atomico (le ODR somente, inverte via BSRR - mesmo padrao do
 * led_toggle). Usado por modos de injecao/ignicao que alternam o nivel
 * (batch fire / rotario). N ao aplica polaridade: inverte o nivel bruto. */
static inline __attribute__((always_inline)) void inj_toggle(uint8_t n) {
  const uint32_t mask = 1u << (11 + n);
  const uint32_t b = (BOARD_PORT_INJ->ODR & mask) ? (mask << 16) : mask;
  BOARD_PORT_INJ->BSRR = b;
}

static inline __attribute__((always_inline)) void ign_toggle(uint8_t n) {
  GPIO_TypeDef* port = (n == 1) ? BOARD_PORT_IGN1 : BOARD_PORT_IGN2;
  const uint32_t mask = (n == 1) ? BOARD_MASK_IGN1 : BOARD_MASK_IGN2;
  const uint32_t b = (port->ODR & mask) ? (mask << 16) : mask;
  port->BSRR = b;
}

/* ------------------------------------------------------------------ */
/* Lenta: enable PE2, step PE5, dir PE7                                */
/* dir nao e sinal ativo/inativo: e gravado como nivel logico direto,  */
/* sem passaro pela polaridade do grupo.                               */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void idle_en_on() {
  BOARD_PORT_IDLE_EN->BSRR = board_bsrr_active(BOARD_MASK_IDLE_EN, BOARD_IDLE_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void idle_en_off() {
  BOARD_PORT_IDLE_EN->BSRR = board_bsrr_inactive(BOARD_MASK_IDLE_EN, BOARD_IDLE_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void idle_step_on() {
  BOARD_PORT_IDLE_STEP->BSRR = board_bsrr_active(BOARD_MASK_IDLE_STEP, BOARD_IDLE_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void idle_step_off() {
  BOARD_PORT_IDLE_STEP->BSRR = board_bsrr_inactive(BOARD_MASK_IDLE_STEP, BOARD_IDLE_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void idle_dir_set(bool dir) {
  BOARD_PORT_IDLE_DIR->BSRR = dir ? BOARD_MASK_IDLE_DIR : (BOARD_MASK_IDLE_DIR << 16);
}

/* ------------------------------------------------------------------ */
/* Bomba (PE3), ventoinha (PE6), compressor A/C (PC6)                  */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void pump_on() {
  BOARD_PORT_PUMP->BSRR = board_bsrr_active(BOARD_MASK_PUMP, BOARD_PUMP_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void pump_off() {
  BOARD_PORT_PUMP->BSRR = board_bsrr_inactive(BOARD_MASK_PUMP, BOARD_PUMP_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void fan_on() {
  BOARD_PORT_FAN->BSRR = board_bsrr_active(BOARD_MASK_FAN, BOARD_FAN_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void fan_off() {
  BOARD_PORT_FAN->BSRR = board_bsrr_inactive(BOARD_MASK_FAN, BOARD_FAN_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void ac_comp_on() {
  BOARD_PORT_AC_COMP->BSRR = board_bsrr_active(BOARD_MASK_AC_COMP, BOARD_AC_COMP_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void ac_comp_off() {
  BOARD_PORT_AC_COMP->BSRR = board_bsrr_inactive(BOARD_MASK_AC_COMP, BOARD_AC_COMP_ACTIVE_HIGH);
}

/* ------------------------------------------------------------------ */
/* Reles: n = 1 (PC7), 2 (PD3), 3 (PE9)                                */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void relay_on(uint8_t n) {
  if (n == 1) {
    BOARD_PORT_RELAY1->BSRR = board_bsrr_active(BOARD_MASK_RELAY1, BOARD_RELAY_ACTIVE_HIGH);
  } else if (n == 2) {
    BOARD_PORT_RELAY2->BSRR = board_bsrr_active(BOARD_MASK_RELAY2, BOARD_RELAY_ACTIVE_HIGH);
  } else {
    BOARD_PORT_RELAY3->BSRR = board_bsrr_active(BOARD_MASK_RELAY3, BOARD_RELAY_ACTIVE_HIGH);
  }
}

static inline __attribute__((always_inline)) void relay_off(uint8_t n) {
  if (n == 1) {
    BOARD_PORT_RELAY1->BSRR = board_bsrr_inactive(BOARD_MASK_RELAY1, BOARD_RELAY_ACTIVE_HIGH);
  } else if (n == 2) {
    BOARD_PORT_RELAY2->BSRR = board_bsrr_inactive(BOARD_MASK_RELAY2, BOARD_RELAY_ACTIVE_HIGH);
  } else {
    BOARD_PORT_RELAY3->BSRR = board_bsrr_inactive(BOARD_MASK_RELAY3, BOARD_RELAY_ACTIVE_HIGH);
  }
}

/* ------------------------------------------------------------------ */
/* Tachometro (PC13, sempre ativo em alto) e LED (PA1)                 */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void tach_on() {
  BOARD_PORT_TACH->BSRR = BOARD_MASK_TACH;
}

static inline __attribute__((always_inline)) void tach_off() {
  BOARD_PORT_TACH->BSRR = BOARD_MASK_TACH << 16;
}

static inline __attribute__((always_inline)) void led_on() {
  BOARD_PORT_LED->BSRR = board_bsrr_active(BOARD_MASK_LED, BOARD_LED_ACTIVE_HIGH);
}

static inline __attribute__((always_inline)) void led_off() {
  BOARD_PORT_LED->BSRR = board_bsrr_inactive(BOARD_MASK_LED, BOARD_LED_ACTIVE_HIGH);
}

/* Toggle: le o nivel atual de ODR (somente leitura) e inverte via BSRR.
 * Nunca ha escrita em ODR. */
static inline __attribute__((always_inline)) void led_toggle() {
  const uint32_t mask = (BOARD_PORT_LED->ODR & BOARD_MASK_LED) != 0
                            ? (BOARD_MASK_LED << 16)
                            : BOARD_MASK_LED;
  BOARD_PORT_LED->BSRR = mask;
}

/* ------------------------------------------------------------------ */
/* CS da flash (PA15): ativo em baixo, repouso em alto (fixo)          */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void flash_cs_low() {
  BOARD_PORT_FLASH_CS->BSRR = BOARD_MASK_FLASH_CS;
}

static inline __attribute__((always_inline)) void flash_cs_high() {
  BOARD_PORT_FLASH_CS->BSRR = BOARD_MASK_FLASH_CS << 16;
}

/* ------------------------------------------------------------------ */
/* Leituras por IDR                                                    */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) bool crank_level() {
  return (BOARD_PORT_CRANK->IDR & BOARD_MASK_CRANK) != 0;
}

static inline __attribute__((always_inline)) bool cam_level() {
  return (BOARD_PORT_CAM->IDR & BOARD_MASK_CAM) != 0;
}

static inline __attribute__((always_inline)) bool flex_level() {
  return (BOARD_PORT_FLEX->IDR & BOARD_MASK_FLEX) != 0;
}

/* Unica entrada com polaridade definivel (BOARD_AC_REQ_ACTIVE_HIGH). */
static inline __attribute__((always_inline)) bool ac_request_active() {
  const bool high = (BOARD_PORT_AC_REQ->IDR & BOARD_MASK_AC_REQ) != 0;
  return BOARD_AC_REQ_ACTIVE_HIGH ? high : !high;
}

/* ------------------------------------------------------------------ */
/* Estado seguro: todas as saidas no nivel inativo, no maximo uma      */
/* escrita BSRR por porta. Chamada de handlers de falha: sem pilha     */
/* profunda, sem HAL, sem dependencias. idle_dir e deixado como esta:  */
/* direcao nao tem nivel seguro definido.                              */
/* ------------------------------------------------------------------ */
static inline __attribute__((always_inline)) void board_outputs_safe() {
  /* GPIOD: inj1..4, ign1, rele2 */
  BOARD_PORT_INJ->BSRR =
      board_bsrr_inactive(BOARD_MASK_INJ_ALL, BOARD_INJ_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_IGN1, BOARD_IGN_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_RELAY2, BOARD_RELAY_ACTIVE_HIGH);
  /* GPIOB: ign2 */
  BOARD_PORT_IGN2->BSRR =
      board_bsrr_inactive(BOARD_MASK_IGN2, BOARD_IGN_ACTIVE_HIGH);
  /* GPIOE: lenta enable/step, bomba, ventoinha, rele3 */
  BOARD_PORT_IDLE_EN->BSRR =
      board_bsrr_inactive(BOARD_MASK_IDLE_EN, BOARD_IDLE_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_IDLE_STEP, BOARD_IDLE_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_PUMP, BOARD_PUMP_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_FAN, BOARD_FAN_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_RELAY3, BOARD_RELAY_ACTIVE_HIGH);
  /* GPIOC: compressor, rele1, tach */
  BOARD_PORT_AC_COMP->BSRR =
      board_bsrr_inactive(BOARD_MASK_AC_COMP, BOARD_AC_COMP_ACTIVE_HIGH) |
      board_bsrr_inactive(BOARD_MASK_RELAY1, BOARD_RELAY_ACTIVE_HIGH) |
      (BOARD_MASK_TACH << 16); /* tach: sempre ativo em alto */
  /* GPIOA: LED (PA1); CS flash vai para o repouso (alto, ativo em baixo) */
  BOARD_PORT_LED->BSRR =
      board_bsrr_inactive(BOARD_MASK_LED, BOARD_LED_ACTIVE_HIGH) |
      (BOARD_MASK_FLASH_CS << 16);
}

#endif /* BOARD_GPIO_H */
