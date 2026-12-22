/**
 * board_pins.h - Speeduino STM32F407VGT6: pinagem e polaridade.
 *
 * Somente constantes de compilacao. Nenhuma tabela pino->porta em runtime.
 * Portas e mascaras derivadas de numeros de pino; static_asserts conferem a
 * pinagem fixa abaixo.
 */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include <cstdint>
#include "stm32f4xx.h"

/* ------------------------------------------------------------------ */
/* Polaridade: 1 = ativo em nivel alto, 0 = ativo em nivel baixo.      */
/* Unico ponto editavel. Saidas dirigem drivers TC4424 nao inversores: */
/* nivel alto = ativo. Excecao fixa: CS da flash (PA15) ativo em baixo, */
/* repouso em alto.                                                     */
/* ------------------------------------------------------------------ */
#define BOARD_INJ_ACTIVE_HIGH     1
#define BOARD_IGN_ACTIVE_HIGH     1
#define BOARD_IDLE_ACTIVE_HIGH    1
#define BOARD_PUMP_ACTIVE_HIGH    1
#define BOARD_FAN_ACTIVE_HIGH     1
#define BOARD_AC_COMP_ACTIVE_HIGH 1
#define BOARD_RELAY_ACTIVE_HIGH   1
#define BOARD_LED_ACTIVE_HIGH     1
/* Entrada A/C request (PA2, pull-up interno): chave puxa para GND,
 * logo repouso = alto e request = baixo. */
#define BOARD_AC_REQ_ACTIVE_HIGH  0

static_assert(BOARD_INJ_ACTIVE_HIGH == 0 || BOARD_INJ_ACTIVE_HIGH == 1, "BOARD_INJ_ACTIVE_HIGH");
static_assert(BOARD_IGN_ACTIVE_HIGH == 0 || BOARD_IGN_ACTIVE_HIGH == 1, "BOARD_IGN_ACTIVE_HIGH");
static_assert(BOARD_IDLE_ACTIVE_HIGH == 0 || BOARD_IDLE_ACTIVE_HIGH == 1, "BOARD_IDLE_ACTIVE_HIGH");
static_assert(BOARD_PUMP_ACTIVE_HIGH == 0 || BOARD_PUMP_ACTIVE_HIGH == 1, "BOARD_PUMP_ACTIVE_HIGH");
static_assert(BOARD_FAN_ACTIVE_HIGH == 0 || BOARD_FAN_ACTIVE_HIGH == 1, "BOARD_FAN_ACTIVE_HIGH");
static_assert(BOARD_AC_COMP_ACTIVE_HIGH == 0 || BOARD_AC_COMP_ACTIVE_HIGH == 1, "BOARD_AC_COMP_ACTIVE_HIGH");
static_assert(BOARD_RELAY_ACTIVE_HIGH == 0 || BOARD_RELAY_ACTIVE_HIGH == 1, "BOARD_RELAY_ACTIVE_HIGH");
static_assert(BOARD_LED_ACTIVE_HIGH == 0 || BOARD_LED_ACTIVE_HIGH == 1, "BOARD_LED_ACTIVE_HIGH");
static_assert(BOARD_AC_REQ_ACTIVE_HIGH == 0 || BOARD_AC_REQ_ACTIVE_HIGH == 1, "BOARD_AC_REQ_ACTIVE_HIGH");

/* ------------------------------------------------------------------ */
/* Portas (constantes de compilacao; viram imediatos no codigo final)  */
/* ------------------------------------------------------------------ */
// Portas como #define: cast inteiro->ponteiro (GPIOD etc.) nao e
// constant-expression em C++, logo nao pode ser constexpr. #define e
// igualmente resolvido em compilacao e vira imediatno no codigo final.
#define BOARD_PORT_INJ       GPIOD   /* PD12..PD15 */
#define BOARD_PORT_IGN1      GPIOD   /* PD7        */
#define BOARD_PORT_IGN2      GPIOB   /* PB9        */
#define BOARD_PORT_IDLE_EN   GPIOE   /* PE2        */
#define BOARD_PORT_IDLE_STEP GPIOE   /* PE5        */
#define BOARD_PORT_IDLE_DIR  GPIOE   /* PE7        */
#define BOARD_PORT_PUMP      GPIOE   /* PE3        */
#define BOARD_PORT_FAN       GPIOE   /* PE6        */
#define BOARD_PORT_AC_COMP   GPIOC   /* PC6        */
#define BOARD_PORT_RELAY1    GPIOC   /* PC7        */
#define BOARD_PORT_RELAY2    GPIOD   /* PD3        */
#define BOARD_PORT_RELAY3    GPIOE   /* PE9        */
#define BOARD_PORT_TACH      GPIOC   /* PC13       */
#define BOARD_PORT_LED       GPIOA   /* PA1 (LED da placa) */
#define BOARD_PORT_FLASH_CS  GPIOA   /* PA15       */
#define BOARD_PORT_CRANK     GPIOE   /* PE0, EXTI0 */
#define BOARD_PORT_CAM       GPIOE   /* PE1, EXTI1 */
#define BOARD_PORT_FLEX      GPIOD   /* PD4, EXTI4 */
#define BOARD_PORT_AC_REQ    GPIOA   /* PA2        */
/* VSS = PA8 = TIM1_CH1 (alternada, captura de entrada): sem mascara GPIO,
 * mas o numero do pino e usado por attachInterrupt()/setPinMapping(). */
inline constexpr uint8_t  BOARD_PIN_VSS = 8;
static_assert(BOARD_PIN_VSS == 8, "VSS: PA8 (TIM1_CH1)");

/* ------------------------------------------------------------------ */
/* Injetores: PD12..PD15 (contiguos; mask = 1u << (11 + n))            */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_INJ1 = 12;
inline constexpr uint8_t  BOARD_PIN_INJ2 = 13;
inline constexpr uint8_t  BOARD_PIN_INJ3 = 14;
inline constexpr uint8_t  BOARD_PIN_INJ4 = 15;
inline constexpr uint32_t BOARD_MASK_INJ1 = 1u << BOARD_PIN_INJ1;
inline constexpr uint32_t BOARD_MASK_INJ2 = 1u << BOARD_PIN_INJ2;
inline constexpr uint32_t BOARD_MASK_INJ3 = 1u << BOARD_PIN_INJ3;
inline constexpr uint32_t BOARD_MASK_INJ4 = 1u << BOARD_PIN_INJ4;
inline constexpr uint32_t BOARD_MASK_INJ_ALL =
    BOARD_MASK_INJ1 | BOARD_MASK_INJ2 | BOARD_MASK_INJ3 | BOARD_MASK_INJ4;

static_assert(BOARD_PIN_INJ1 == 12 && BOARD_PIN_INJ2 == 13 &&
              BOARD_PIN_INJ3 == 14 && BOARD_PIN_INJ4 == 15, "injetores devem ser PD12..PD15");
static_assert(BOARD_MASK_INJ_ALL == (0xFu << 12), "mascaras dos injetores devem ser contiguas");
static_assert(BOARD_MASK_INJ1 == (1u << 12) && BOARD_MASK_INJ4 == (1u << 15), "mascara inj");

/* ------------------------------------------------------------------ */
/* Ignicao: ign1 = PD7, ign2 = PB9                                     */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_IGN1 = 7;
inline constexpr uint8_t  BOARD_PIN_IGN2 = 9;
inline constexpr uint32_t BOARD_MASK_IGN1 = 1u << BOARD_PIN_IGN1;
inline constexpr uint32_t BOARD_MASK_IGN2 = 1u << BOARD_PIN_IGN2;

static_assert(BOARD_PIN_IGN1 == 7 && BOARD_PIN_IGN2 == 9, "ignicao: PD7 e PB9");
static_assert(BOARD_MASK_IGN1 == (1u << 7) && BOARD_MASK_IGN2 == (1u << 9), "mascara ign");

/* ------------------------------------------------------------------ */
/* Lenta: enable = PE2, step = PE5, dir = PE7                          */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_IDLE_EN = 2;
inline constexpr uint8_t  BOARD_PIN_IDLE_STEP = 5;
inline constexpr uint8_t  BOARD_PIN_IDLE_DIR = 7;
inline constexpr uint32_t BOARD_MASK_IDLE_EN = 1u << BOARD_PIN_IDLE_EN;
inline constexpr uint32_t BOARD_MASK_IDLE_STEP = 1u << BOARD_PIN_IDLE_STEP;
inline constexpr uint32_t BOARD_MASK_IDLE_DIR = 1u << BOARD_PIN_IDLE_DIR;

static_assert(BOARD_PIN_IDLE_EN == 2 && BOARD_PIN_IDLE_STEP == 5 &&
              BOARD_PIN_IDLE_DIR == 7, "lenta: PE2, PE5, PE7");

/* ------------------------------------------------------------------ */
/* Bomba PE3, ventoinha PE6, compressor A/C PC6                        */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_PUMP = 3;
inline constexpr uint8_t  BOARD_PIN_FAN = 6;
inline constexpr uint8_t  BOARD_PIN_AC_COMP = 6;
inline constexpr uint32_t BOARD_MASK_PUMP = 1u << BOARD_PIN_PUMP;
inline constexpr uint32_t BOARD_MASK_FAN = 1u << BOARD_PIN_FAN;
inline constexpr uint32_t BOARD_MASK_AC_COMP = 1u << BOARD_PIN_AC_COMP;

static_assert(BOARD_PIN_PUMP == 3, "bomba: PE3");
static_assert(BOARD_PIN_FAN == 6, "ventoinha: PE6");
static_assert(BOARD_PIN_AC_COMP == 6, "compressor: PC6");

/* ------------------------------------------------------------------ */
/* Reles: rele1 = PC7, rele2 = PD3, rele3 = PE9                        */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_RELAY1 = 7;
inline constexpr uint8_t  BOARD_PIN_RELAY2 = 3;
inline constexpr uint8_t  BOARD_PIN_RELAY3 = 9;
inline constexpr uint32_t BOARD_MASK_RELAY1 = 1u << BOARD_PIN_RELAY1;
inline constexpr uint32_t BOARD_MASK_RELAY2 = 1u << BOARD_PIN_RELAY2;
inline constexpr uint32_t BOARD_MASK_RELAY3 = 1u << BOARD_PIN_RELAY3;

static_assert(BOARD_PIN_RELAY1 == 7 && BOARD_PIN_RELAY2 == 3 &&
              BOARD_PIN_RELAY3 == 9, "reles: PC7, PD3, PE9");

/* ------------------------------------------------------------------ */
/* Tachometro PC13, LED PA1, CS flash PA15                             */
/* Tach: sempre ativo em alto (sinal de rotacao, dreno fraco).         */
/* CS flash: sempre ativo em baixo, repouso em alto (fixo, sem #define). */
/* LED: PA1 e o LED da placa de desenvolvimento (indicador 4 Hz).       */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_TACH = 13;
inline constexpr uint8_t  BOARD_PIN_LED = 1;
inline constexpr uint8_t  BOARD_PIN_FLASH_CS = 15;
inline constexpr uint32_t BOARD_MASK_TACH = 1u << BOARD_PIN_TACH;
inline constexpr uint32_t BOARD_MASK_LED = 1u << BOARD_PIN_LED;
inline constexpr uint32_t BOARD_MASK_FLASH_CS = 1u << BOARD_PIN_FLASH_CS;

static_assert(BOARD_PIN_TACH == 13, "tachometro: PC13");
static_assert(BOARD_PIN_LED == 1, "LED: PA1 (indicador de funcionamento)");
static_assert(BOARD_PIN_FLASH_CS == 15, "CS flash: PA15");

/* ------------------------------------------------------------------ */
/* Entradas digitais (leitura por IDR, sem polaridade)                 */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t  BOARD_PIN_CRANK = 0;
inline constexpr uint8_t  BOARD_PIN_CAM = 1;
inline constexpr uint8_t  BOARD_PIN_FLEX = 4;
inline constexpr uint8_t  BOARD_PIN_AC_REQ = 2;
inline constexpr uint32_t BOARD_MASK_CRANK = 1u << BOARD_PIN_CRANK;
inline constexpr uint32_t BOARD_MASK_CAM = 1u << BOARD_PIN_CAM;
inline constexpr uint32_t BOARD_MASK_FLEX = 1u << BOARD_PIN_FLEX;
inline constexpr uint32_t BOARD_MASK_AC_REQ = 1u << BOARD_PIN_AC_REQ;

static_assert(BOARD_PIN_CRANK == 0, "crank: PE0");
static_assert(BOARD_PIN_CAM == 1, "cam: PE1");
static_assert(BOARD_PIN_FLEX == 4, "flex: PD4");
static_assert(BOARD_PIN_AC_REQ == 2, "A/C request: PA2");

/* ------------------------------------------------------------------ */
/* Linhas EXTI usadas                                                   */
/* ------------------------------------------------------------------ */
inline constexpr uint8_t BOARD_EXTI_LINE_CRANK = 0;
inline constexpr uint8_t BOARD_EXTI_LINE_CAM = 1;
inline constexpr uint8_t BOARD_EXTI_LINE_FLEX = 4;

static_assert(BOARD_EXTI_LINE_CRANK == 0 && BOARD_EXTI_LINE_CAM == 1 &&
              BOARD_EXTI_LINE_FLEX == 4, "EXTI: crank=0, cam=1, flex=4");

#endif /* BOARD_PINS_H */
