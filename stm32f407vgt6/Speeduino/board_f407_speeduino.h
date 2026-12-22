/**
 * board_f407_speeduino.h - Board header Speeduino para STM32F407VGT6 (CubeMX).
 *
 * Adaptacao da API de board do Speeduino (boards_f407_speeduino.h original)
 * para o hardware FIXO desta porta:
 *
 *   TIM2 (32-bit, 1 us) : contador livre (micros) + comparadores CH1..CH4 = INJECAO
 *   TIM5 (32-bit, 1 us) : comparadores CH1..CH2 = IGNICAO (so 2 em uso)
 *   TIM3 (16-bit, 1 us) : CH1 = passo da lenta (idle)
 *   TIM1 (1 us)         : CH1 input capture = VSS (PA8)
 *   SysTick (1 ms)      : oneMSInterval() (HAL usa TIM6 como timebase, logo
 *                         o SysTick esta livre)
 *
 * Diferencas vs. board_stm32_official.h original:
 *   - Timers de 32 bits a 1 us/tick (nao 16 bits a 4 us): uS_TO_TIMER_COMPARE
 *     e identidade e MAX_TIMER_PERIOD e grande.
 *   - Saidas de injecao/ignicao sao GPIO comutado no ISR (modo OC "No
 *     Output"), via camada Board/ (inj_on/off, ign_on/off). Os callbacks de
 *     schedule sao ligados pelos hooks board_on_fuel_compare/ign_compare.
 *   - NAO ha timers PWM para boost/VVT/fan (TIM1 e captura VSS). Fan/bomba/
 *     compressor sao GPIO on/off; boost/VVT ficam desativados nesta porta.
 *   - INJ_CHANNELS = 4, IGN_CHANNELS = 2.
 */
#ifndef BOARD_F407_SPEEDUINO_H
#define BOARD_F407_SPEEDUINO_H

#include <stdint.h>
#include "stm32f4xx.h"
#include "stm32_core.h"   // para ARD_PIN / ARD_PORT_* (constantes A0..A8 abaixo)

/* ------------------------------------------------------------------ */
/* Geral                                                                */
/* ------------------------------------------------------------------ */
#define PORT_TYPE       uint32_t
#define PINMASK_TYPE    uint32_t
#define COMPARE_TYPE    uint32_t   // timers de 32 bits
#define COUNTER_TYPE    uint32_t
#define SERIAL_BUFFER_SIZE 517
#define FPU_MAX_SIZE    32         // Cortex-M4F tem FPU

/* ------------------------------------------------------------------ */
/* Emulacao de EEPROM: flash SPI W25Q16 (lib SPIAsEEPROM do Speeduino)  */
/*   SPI1: PB3=SCK, PB4=MISO, PB5=MOSI (CubeMX: master, mode 0, /4)     */
/*   CS:   PA15 (ativo em baixo; repouso alto - Board/ flash_cs_low/high)*/
/* W25Q16 suportado pelo winbondflash (JEDEC ID 0x4015, 2 MB).          */
/* Regiao de emulacao: 255 setores x 4 KB a partir de 1 MB (metade      */
/* superior do flash; metade inferior fica livre) => 255*31 = 7905       */
/* bytes de EEPROM emulada (layout do Speeduino usa ate ~4 KB).         */
/* ------------------------------------------------------------------ */
#define USE_SPI_EEPROM  ARD_PIN(ARD_PORT_A, 15)   // CS = PA15
#define EEPROM_LIB_H    "src/SPIAsEEPROM/SPIAsEEPROM.h"
typedef uint16_t eeprom_address_t;
#include EEPROM_LIB_H
extern SPIClass SPI_for_flash;
extern EEPROM_Emulation_Config EmulatedEEPROMMconfig;
extern Flash_SPI_Config SPIconfig;
extern SPI_EEPROM_Class EEPROM;

#define RTC_LIB_H       "compat/rtc_stub.h"

#define TIMER_RESOLUTION 1         // 1 us por tick

#define micros_safe()  micros()    // alias (nao ha ISR de micros nesta porta)

#ifndef NUM_DIGITAL_PINS
#define NUM_DIGITAL_PINS 64
#endif
#define BOARD_MAX_DIGITAL_PINS NUM_DIGITAL_PINS
#define BOARD_MAX_IO_PINS      NUM_DIGITAL_PINS

// Constantes de entrada analogica A0..A8. Entradas ADC desta porta (camada
// Board/): PA0, PA4, PB1, PC0..PC5.
//   A0=PA0  (IN0,  fuel pressure)   A1=PA4  (IN4,  oil pressure)
//   A2=PB1  (IN9,  baro)            A3=PC0  (IN10, iat)
//   A4=PC1  (IN11, tps)             A5=PC2  (IN12, map)
//   A6=PC3  (IN13, clt)             A7=PC4  (IN14, o2)
//   A8=PC5  (IN15, vbat)
#define A0 ARD_PIN(ARD_PORT_A, 0)   // PA0
#define A1 ARD_PIN(ARD_PORT_A, 4)   // PA4
#define A2 ARD_PIN(ARD_PORT_B, 1)   // PB1
#define A3 ARD_PIN(ARD_PORT_C, 0)   // PC0
#define A4 ARD_PIN(ARD_PORT_C, 1)   // PC1
#define A5 ARD_PIN(ARD_PORT_C, 2)   // PC2
#define A6 ARD_PIN(ARD_PORT_C, 3)   // PC3
#define A7 ARD_PIN(ARD_PORT_C, 4)   // PC4
#define A8 ARD_PIN(ARD_PORT_C, 5)   // PC5
// A porta tem 9 entradas ADC reais (A0..A8). O codigo do Speeduino
// referencia A9..A15 (Mega AVR tem 16); estao mapeadas para pinos nao
// usados somente para compilacao - nunca serao lidas (a tune usa A0..A8).
#define A9  ARD_PIN(ARD_PORT_A, 5)  // PA5 (nao usado)
#define A10 ARD_PIN(ARD_PORT_A, 6)  // PA6 (nao usado)
#define A11 ARD_PIN(ARD_PORT_A, 7)  // PA7 (nao usado)
#define A12 ARD_PIN(ARD_PORT_B, 0)  // PB0 (nao usado)
#define A13 ARD_PIN(ARD_PORT_B, 2)  // PB2 (nao usado)
#define A14 ARD_PIN(ARD_PORT_B, 10) // PB10 (nao usado)
#define A15 ARD_PIN(ARD_PORT_B, 11) // PB11 (nao usado)

void     initBoard(void);
uint16_t freeRam(void);
void     doSystemReset(void);
void     jumpToBootloader(void);

/* ------------------------------------------------------------------ */
/* Schedules: injecao = TIM2 CH1..CH4, ignicao = TIM5 CH1..CH2          */
/*                                                                      */
/* TIM2 e o contador livre de micros(); seus CC1..CC4 disparam as       */
/* interrupcoes de injecao. TIM5 CH1..CH2 disparam as de ignicao.       */
/*                                                                      */
/* IGN3..IGN5 sao referenciados sem guarda no scheduler.cpp original    */
/* (ignitionSchedule3/4/5 sao definidos incondicionalmente). Como       */
/* IGN_CHANNELS == 2, eles nunca sao usados: mapeia-se para registradores*/
/* inofensivos e os ENABLE/DISABLE sao no-op (reset() no init nao pode  */
/* habilitar interrupcao de canal inexistente).                          */
/* ------------------------------------------------------------------ */
#define FUEL1_COUNTER (TIM2)->CNT
#define FUEL2_COUNTER (TIM2)->CNT
#define FUEL3_COUNTER (TIM2)->CNT
#define FUEL4_COUNTER (TIM2)->CNT

#define IGN1_COUNTER (TIM5)->CNT
#define IGN2_COUNTER (TIM5)->CNT

#define FUEL1_COMPARE (TIM2)->CCR1
#define FUEL2_COMPARE (TIM2)->CCR2
#define FUEL3_COMPARE (TIM2)->CCR3
#define FUEL4_COMPARE (TIM2)->CCR4

#define IGN1_COMPARE (TIM5)->CCR1
#define IGN2_COMPARE (TIM5)->CCR2

// Inertes (IGN_CHANNELS == 2): jamais habilitados.
#define IGN3_COUNTER (TIM5)->CNT
#define IGN4_COUNTER (TIM5)->CNT
#define IGN5_COUNTER (TIM5)->CNT
#define IGN3_COMPARE (TIM5)->CCR3
#define IGN4_COMPARE (TIM5)->CCR4
#define IGN5_COMPARE (TIM5)->CCR3

// Injecao: limpa o flag do canal e habilita a interrupcao de comparacao.
// TIM2 ja esta em marcha (CEN) por ser o relogio de micros(); mesmo assim
// reafirma-se CEN por seguranca.
static inline void FUEL1_TIMER_ENABLE(void) { TIM2->SR = ~TIM_SR_CC1IF; TIM2->DIER |= TIM_DIER_CC1IE; TIM2->CR1 |= TIM_CR1_CEN; }
static inline void FUEL2_TIMER_ENABLE(void) { TIM2->SR = ~TIM_SR_CC2IF; TIM2->DIER |= TIM_DIER_CC2IE; TIM2->CR1 |= TIM_CR1_CEN; }
static inline void FUEL3_TIMER_ENABLE(void) { TIM2->SR = ~TIM_SR_CC3IF; TIM2->DIER |= TIM_DIER_CC3IE; TIM2->CR1 |= TIM_CR1_CEN; }
static inline void FUEL4_TIMER_ENABLE(void) { TIM2->SR = ~TIM_SR_CC4IF; TIM2->DIER |= TIM_DIER_CC4IE; TIM2->CR1 |= TIM_CR1_CEN; }

static inline void FUEL1_TIMER_DISABLE(void) { TIM2->DIER &= ~TIM_DIER_CC1IE; }
static inline void FUEL2_TIMER_DISABLE(void) { TIM2->DIER &= ~TIM_DIER_CC2IE; }
static inline void FUEL3_TIMER_DISABLE(void) { TIM2->DIER &= ~TIM_DIER_CC3IE; }
static inline void FUEL4_TIMER_DISABLE(void) { TIM2->DIER &= ~TIM_DIER_CC4IE; }

// Ignicao: TIM5 CH1..CH2 reais.
static inline void IGN1_TIMER_ENABLE(void) { TIM5->SR = ~TIM_SR_CC1IF; TIM5->DIER |= TIM_DIER_CC1IE; TIM5->CR1 |= TIM_CR1_CEN; }
static inline void IGN2_TIMER_ENABLE(void) { TIM5->SR = ~TIM_SR_CC2IF; TIM5->DIER |= TIM_DIER_CC2IE; TIM5->CR1 |= TIM_CR1_CEN; }
static inline void IGN1_TIMER_DISABLE(void) { TIM5->DIER &= ~TIM_DIER_CC1IE; }
static inline void IGN2_TIMER_DISABLE(void) { TIM5->DIER &= ~TIM_DIER_CC2IE; }

// Inertes (no-op): IGN3..IGN5 nunca sao habilitados (IGN_CHANNELS == 2).
static inline void IGN3_TIMER_ENABLE(void)  {}
static inline void IGN4_TIMER_ENABLE(void)  {}
static inline void IGN5_TIMER_ENABLE(void)  {}
static inline void IGN3_TIMER_DISABLE(void) {}
static inline void IGN4_TIMER_DISABLE(void) {}
static inline void IGN5_TIMER_DISABLE(void) {}

// Timer de 32 bits a 1 us: conversao e identidade; periodo maximo e enorme.
#define MAX_TIMER_PERIOD      (1UL << 31)   // ~35,8 min em us (limites praticos)
#define uS_TO_TIMER_COMPARE(uS1) ((uS1))    // 1 tick = 1 us

/* ------------------------------------------------------------------ */
/* Auxiliares: sem timers PWM nesta porta (TIM1 = captura VSS).         */
/* Fan/bomba/compressor sao GPIO on/off (tratados em auxiliaries).      */
/* Boost/VVT desativados. Macros no-op para o codigo compilar.          */
/* ------------------------------------------------------------------ */
#define ENABLE_BOOST_TIMER()   do {} while (0)
#define DISABLE_BOOST_TIMER()  do {} while (0)
#define ENABLE_VVT_TIMER()     do {} while (0)
#define DISABLE_VVT_TIMER()    do {} while (0)
#define ENABLE_FAN_TIMER()     do {} while (0)
#define DISABLE_FAN_TIMER()    do {} while (0)

// Sem registrador de comparacao real; usa o CCR4 do TIM1 (canal nao usado -
// o TIM1 so tem o CH1 em captura VSS) somente para satisfazer referencias de
// compilacao em auxiliaries.cpp. Nesta porta fan e on/off (GPIO) e
// boost/vvt ficam desativados, logo esses compares nunca sao escritos.
#define BOOST_TIMER_COMPARE   (TIM1)->CCR4
#define BOOST_TIMER_COUNTER   (TIM1)->CNT
#define VVT_TIMER_COMPARE     (TIM1)->CCR4
#define VVT_TIMER_COUNTER     (TIM1)->CNT
#define FAN_TIMER_COMPARE     (TIM1)->CCR4
#define FAN_TIMER_COUNTER     (TIM1)->CNT

/* ------------------------------------------------------------------ */
/* Lenta: TIM3 CH1 (passo), contador TIM3->CNT                          */
/* ------------------------------------------------------------------ */
#define IDLE_COUNTER (TIM3)->CNT
#define IDLE_COMPARE (TIM3)->CCR1

static inline void IDLE_TIMER_ENABLE(void)  { TIM3->SR = ~TIM_SR_CC1IF; TIM3->DIER |= TIM_DIER_CC1IE; TIM3->CR1 |= TIM_CR1_CEN; }
static inline void IDLE_TIMER_DISABLE(void) { TIM3->DIER &= ~TIM_DIER_CC1IE; }

/* ------------------------------------------------------------------ */
/* CAN / serial secundaria (Fase 2/3)                                   */
/* ------------------------------------------------------------------ */
#define secondarySerial_AVAILABLE   // Fase 2b: USB CDC (USB nativo) como serial secundaria
#define SECONDARY_SERIAL_T Stream   // pSecondarySerial e Stream* (aponta para UsbCdc)

/* CAN nativo: apenas broadcast Haltech (TX) via bxCAN HAL.
 * Rececao, OBD, TS-CAN, WBO CAN, aux CAN estao desativados (stubs). */
#define NATIVE_CAN_AVAILABLE

#endif // BOARD_F407_SPEEDUINO_H
