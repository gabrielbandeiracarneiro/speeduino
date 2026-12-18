#ifndef STM32CUBE_H
#define STM32CUBE_H

#include "speeduino.h"
#include <stdint.h>
#include <stdbool.h>

/*
 ***********************************************************************************************************
 * Pinout Personalizado - Conforme especificação do usuário
 ***********************************************************************************************************
 * 
 * Entradas Analógicas:
 * PA0  - Fuel Pressure
 * PA1  - AIN_3
 * PA4  - Oil Pressure
 * PC0  - IAT (Intake Air Temp)
 * PC1  - TPS (Throttle Position)
 * PC2  - MAP (Manifold Absolute Pressure)
 * PC3  - CLT (Coolant Temp)
 * PC4  - O2 (Primary O2)
 * PC5  - Vbat (Battery Voltage)
 * PB1  - Baro (Barometric Pressure)
 * PD4  - Flex Fuel
 * 
 * Entradas Digitais:
 * PA2  - A/C Request
 * PA8  - VSS (Vehicle Speed Sensor)
 * PC13 - RPM (Primary Trigger / Crank)
 * PE0  - Rotação (Crank Position)
 * PE1  - Fase (Cam Position / Phase)
 * 
 * Saídas Injeção:
 * PD12 - INJ1
 * PD13 - INJ2
 * PD14 - INJ3
 * PD15 - INJ4
 * 
 * Saídas Ignição:
 * PD7  - IGN1
 * PB9  - IGN2
 * 
 * Idle Stepper:
 * PE2  - Enable Idle
 * PE5  - Step Idle
 * PE7  - Dir Idle
 * 
 * Comunicação Serial:
 * PA9  - Serial TX (USART1_TX)
 * PA10 - Serial RX (USART1_RX)
 * 
 * CAN Bus:
 * PD0  - CAN RX
 * PD1  - CAN TX
 * 
 * Saídas Auxiliares:
 * PE3  - Fuel Pump (Bomba)
 * PE6  - Fan (Ventoinha)
 * PC6  - A/C Compressor
 * PC7  - Relay 1
 * PD3  - Relay 2
 * PE9  - Relay 3
 * 
 ***********************************************************************************************************
 */

// ============================================================================
// PIN DEFINITIONS - MAPEAMENTO EXATO DO USUÁRIO
// ============================================================================

// Entradas Analógicas
#define PIN_FUEL_PRESSURE     PA0   // ADC1_IN0  - Pressão de combustível
#define PIN_AIN_3             PA1   // ADC1_IN1  - AIN_3
#define PIN_OIL_PRESSURE      PA4   // ADC1_IN4  - Pressão de óleo
#define PIN_IAT               PC0   // ADC1_IN10 - Temperatura ar admissão (IAT)
#define PIN_TPS               PC1   // ADC1_IN11 - Posição borboleta (TPS)
#define PIN_MAP               PC2   // ADC1_IN12 - Pressão coletor (MAP)
#define PIN_CLT               PC3   // ADC1_IN13 - Temperatura água (CLT)
#define PIN_O2                PC4   // ADC1_IN14 - Sonda lambda (O2)
#define PIN_VBAT              PC5   // ADC1_IN15 - Tensão bateria (Vbat)
#define PIN_BARO              PB1   // ADC2_IN9  - Pressão barométrica (Baro)

// Flex Fuel - PWM/Frequência (NÃO é ADC!)
#define PIN_FLEX_FUEL         PD4   // GPIO/EXTI4 - Flex Fuel PWM (frequência + duty cycle)

// Entradas Digitais / Triggers
#define PIN_AC_REQUEST        PA2   // GPIO      - Request A/C
#define PIN_VSS               PA8   // GPIO/TIM1 - Sensor velocidade veículo (VSS)
#define PIN_RPM_PRIMARY       PC13  // GPIO/EXTI - Trigger primário RPM (Crank)
#define PIN_CRANK_POS         PE0   // GPIO/EXTI - Posição virabrequim (Rotação)
#define PIN_CAM_POS           PE1   // GPIO/EXTI - Posição comando (Fase)

// Injeção
#define PIN_INJ1              PD12  // TIM4_CH1  - Injetor 1
#define PIN_INJ2              PD13  // TIM4_CH2  - Injetor 2
#define PIN_INJ3              PD14  // TIM4_CH3  - Injetor 3
#define PIN_INJ4              PD15  // TIM4_CH4  - Injetor 4

// Ignição
#define PIN_IGN1              PD7   // GPIO      - Ignição 1
#define PIN_IGN2              PB9   // GPIO/TIM4 - Ignição 2

// Idle Stepper
#define PIN_IDLE_ENABLE       PE2   // GPIO      - Enable stepper idle
#define PIN_IDLE_STEP         PE5   // GPIO/TIM9 - Step stepper idle
#define PIN_IDLE_DIR          PE7   // GPIO      - Direction stepper idle

// Serial
#define PIN_SERIAL_TX         PA9   // USART1_TX - Serial TX
#define PIN_SERIAL_RX         PA10  // USART1_RX - Serial RX

// CAN
#define PIN_CAN_RX            PD0   // CAN1_RX   - CAN RX
#define PIN_CAN_TX            PD1   // CAN1_TX   - CAN TX

// Saídas Auxiliares
#define PIN_FUEL_PUMP         PE3   // GPIO      - Bomba combustível
#define PIN_FAN               PE6   // GPIO/TIM9 - Ventoinha
#define PIN_AC_COMPRESSOR     PC6   // GPIO      - Compressor A/C
#define PIN_RELAY1            PC7   // GPIO      - Relé 1
#define PIN_RELAY2            PD3   // GPIO      - Relé 2
#define PIN_RELAY3            PE9   // GPIO      - Relé 3

// LED Built-in (mantém padrão da placa)
#define LED_BUILTIN           PA7   // ADC1_IN7  - LED onboard

// ============================================================================
// CONFIGURAÇÕES GERAIS
// ============================================================================
#define PORT_TYPE uint32_t
#define PINMASK_TYPE uint32_t
#define COMPARE_TYPE uint16_t
#define COUNTER_TYPE uint16_t
#define SERIAL_BUFFER_SIZE 517
#define FPU_MAX_SIZE 32
#define micros_safe() micros()
#define TIMER_RESOLUTION 4

// EEPROM - Flash interno STM32F407
#define EEPROM_LIB_H "src/FlashStorage/FlashAsEEPROM.h"
typedef uint16_t eeprom_address_t;
#include EEPROM_LIB_H
extern InternalSTM32F4_EEPROM_Class EEPROM;

#define RTC_LIB_H "STM32RTC.h"

#ifndef word
#define word(h, l) ((h << 8) | l)
#endif

#define NUM_DIGITAL_PINS 75
#define BOARD_MAX_DIGITAL_PINS NUM_DIGITAL_PINS
#define BOARD_MAX_IO_PINS NUM_DIGITAL_PINS

// Pinos reservados (USB, SWD, OSC)
#define pinIsReserved(pin)  ( ((pin) == PA11) || ((pin) == PA12) || ((pin) == PA13) || ((pin) == PA14) || ((pin) == PA15) || ((pin) == PB3) || ((pin) == PB4) || ((pin) == PC14) || ((pin) == PC15) || ((pin) == PD0) || ((pin) == PD1) )

#define PWM_FAN_AVAILABLE

#define SD_LOGGING
#define RTC_ENABLED

#ifdef SD_LOGGING
extern SPIClass SD_SPI;
#define SD_CONFIG SdSpiConfig(SD_CS_PIN, DEDICATED_SPI, SD_SCK_MHZ(50), &SD_SPI)
#endif

#define USE_SERIAL3

// ============================================================================
// MAPEAMENTO DE TIMERS PARA SCHEDULES
// ============================================================================
/*
 * TIMER1 (TIM1)  - Auxiliares (Fan, Boost, VVT, Idle PWM)
 * TIMER2 (TIM2)  - Ignição 1-4 (PD7, PB9, etc via GPIO/OC)
 * TIMER3 (TIM3)  - Injeção 1-4 (PD12-15 via TIM4)
 * TIMER4 (TIM4)  - Ignição 5-8 / Injeção 5-8
 * TIMER5 (TIM5)  - Injeção 5-8
 * TIMER11 (TIM11)- 1ms interval
 */

#define MAX_TIMER_PERIOD 262140UL
#define uS_TO_TIMER_COMPARE(uS1) ((uS1) >> 2)

// Injeção - Timer 4 (PD12-15)
#define FUEL1_COUNTER (TIM4)->CNT
#define FUEL2_COUNTER (TIM4)->CNT
#define FUEL3_COUNTER (TIM4)->CNT
#define FUEL4_COUNTER (TIM4)->CNT

#define FUEL1_COMPARE (TIM4)->CCR1
#define FUEL2_COMPARE (TIM4)->CCR2
#define FUEL3_COMPARE (TIM4)->CCR3
#define FUEL4_COMPARE (TIM4)->CCR4

// Ignição - Timer 2 (canais mapeados para GPIO via software)
#define IGN1_COUNTER  (TIM2)->CNT
#define IGN2_COUNTER  (TIM2)->CNT
#define IGN3_COUNTER  (TIM2)->CNT
#define IGN4_COUNTER  (TIM2)->CNT

#define IGN1_COMPARE (TIM2)->CCR1
#define IGN2_COMPARE (TIM2)->CCR2
#define IGN3_COMPARE (TIM2)->CCR3
#define IGN4_COMPARE (TIM2)->CCR4

// Injeção 5-8 - Timer 5
#define FUEL5_COUNTER (TIM5)->CNT
#define FUEL6_COUNTER (TIM5)->CNT
#define FUEL7_COUNTER (TIM5)->CNT
#define FUEL8_COUNTER (TIM5)->CNT

#define FUEL5_COMPARE (TIM5)->CCR1
#define FUEL6_COMPARE (TIM5)->CCR2
#define FUEL7_COMPARE (TIM5)->CCR3
#define FUEL8_COMPARE (TIM5)->CCR4

// Ignição 5-8 - Timer 3
#define IGN5_COUNTER  (TIM3)->CNT
#define IGN6_COUNTER  (TIM3)->CNT
#define IGN7_COUNTER  (TIM3)->CNT
#define IGN8_COUNTER  (TIM3)->CNT

#define IGN5_COMPARE (TIM3)->CCR1
#define IGN6_COMPARE (TIM3)->CCR2
#define IGN7_COMPARE (TIM3)->CCR3
#define IGN8_COMPARE (TIM3)->CCR4

// Macros Enable/Disable - Injeção
static inline void FUEL1_TIMER_ENABLE(void) {(TIM4)->CR1 |= TIM_CR1_CEN; (TIM4)->SR = ~TIM_FLAG_CC1; (TIM4)->DIER |= TIM_DIER_CC1IE;}
static inline void FUEL2_TIMER_ENABLE(void) {(TIM4)->CR1 |= TIM_CR1_CEN; (TIM4)->SR = ~TIM_FLAG_CC2; (TIM4)->DIER |= TIM_DIER_CC2IE;}
static inline void FUEL3_TIMER_ENABLE(void) {(TIM4)->CR1 |= TIM_CR1_CEN; (TIM4)->SR = ~TIM_FLAG_CC3; (TIM4)->DIER |= TIM_DIER_CC3IE;}
static inline void FUEL4_TIMER_ENABLE(void) {(TIM4)->CR1 |= TIM_CR1_CEN; (TIM4)->SR = ~TIM_FLAG_CC4; (TIM4)->DIER |= TIM_DIER_CC4IE;}

static inline void FUEL1_TIMER_DISABLE(void) {(TIM4)->DIER &= ~TIM_DIER_CC1IE;}
static inline void FUEL2_TIMER_DISABLE(void) {(TIM4)->DIER &= ~TIM_DIER_CC2IE;}
static inline void FUEL3_TIMER_DISABLE(void) {(TIM4)->DIER &= ~TIM_DIER_CC3IE;}
static inline void FUEL4_TIMER_DISABLE(void) {(TIM4)->DIER &= ~TIM_DIER_CC4IE;}

// Macros Enable/Disable - Ignição
static inline void IGN1_TIMER_ENABLE(void)  {(TIM2)->CR1 |= TIM_CR1_CEN; (TIM2)->SR = ~TIM_FLAG_CC1; (TIM2)->DIER |= TIM_DIER_CC1IE;}
static inline void IGN2_TIMER_ENABLE(void)  {(TIM2)->CR1 |= TIM_CR1_CEN; (TIM2)->SR = ~TIM_FLAG_CC2; (TIM2)->DIER |= TIM_DIER_CC2IE;}
static inline void IGN3_TIMER_ENABLE(void)  {(TIM2)->CR1 |= TIM_CR1_CEN; (TIM2)->SR = ~TIM_FLAG_CC3; (TIM2)->DIER |= TIM_DIER_CC3IE;}
static inline void IGN4_TIMER_ENABLE(void)  {(TIM2)->CR1 |= TIM_CR1_CEN; (TIM2)->SR = ~TIM_FLAG_CC4; (TIM2)->DIER |= TIM_DIER_CC4IE;}

static inline void IGN1_TIMER_DISABLE(void)  {(TIM2)->DIER &= ~TIM_DIER_CC1IE;}
static inline void IGN2_TIMER_DISABLE(void)  {(TIM2)->DIER &= ~TIM_DIER_CC2IE;}
static inline void IGN3_TIMER_DISABLE(void)  {(TIM2)->DIER &= ~TIM_DIER_CC3IE;}
static inline void IGN4_TIMER_DISABLE(void)  {(TIM2)->DIER &= ~TIM_DIER_CC4IE;}

// Injeção 5-8
static inline void FUEL5_TIMER_ENABLE(void) {(TIM5)->CR1 |= TIM_CR1_CEN; (TIM5)->SR = ~TIM_FLAG_CC1; (TIM5)->DIER |= TIM_DIER_CC1IE;}
static inline void FUEL6_TIMER_ENABLE(void) {(TIM5)->CR1 |= TIM_CR1_CEN; (TIM5)->SR = ~TIM_FLAG_CC2; (TIM5)->DIER |= TIM_DIER_CC2IE;}
static inline void FUEL7_TIMER_ENABLE(void) {(TIM5)->CR1 |= TIM_CR1_CEN; (TIM5)->SR = ~TIM_FLAG_CC3; (TIM5)->DIER |= TIM_DIER_CC3IE;}
static inline void FUEL8_TIMER_ENABLE(void) {(TIM5)->CR1 |= TIM_CR1_CEN; (TIM5)->SR = ~TIM_FLAG_CC4; (TIM5)->DIER |= TIM_DIER_CC4IE;}

static inline void FUEL5_TIMER_DISABLE(void) {(TIM5)->DIER &= ~TIM_DIER_CC1IE;}
static inline void FUEL6_TIMER_DISABLE(void) {(TIM5)->DIER &= ~TIM_DIER_CC2IE;}
static inline void FUEL7_TIMER_DISABLE(void) {(TIM5)->DIER &= ~TIM_DIER_CC3IE;}
static inline void FUEL8_TIMER_DISABLE(void) {(TIM5)->DIER &= ~TIM_DIER_CC4IE;}

// Ignição 5-8
static inline void IGN5_TIMER_ENABLE(void)  {(TIM3)->CR1 |= TIM_CR1_CEN; (TIM3)->SR = ~TIM_FLAG_CC1; (TIM3)->DIER |= TIM_DIER_CC1IE;}
static inline void IGN6_TIMER_ENABLE(void)  {(TIM3)->CR1 |= TIM_CR1_CEN; (TIM3)->SR = ~TIM_FLAG_CC2; (TIM3)->DIER |= TIM_DIER_CC2IE;}
static inline void IGN7_TIMER_ENABLE(void)  {(TIM3)->CR1 |= TIM_CR1_CEN; (TIM3)->SR = ~TIM_FLAG_CC3; (TIM3)->DIER |= TIM_DIER_CC3IE;}
static inline void IGN8_TIMER_ENABLE(void)  {(TIM3)->CR1 |= TIM_CR1_CEN; (TIM3)->SR = ~TIM_FLAG_CC4; (TIM3)->DIER |= TIM_DIER_CC4IE;}

static inline void IGN5_TIMER_DISABLE(void)  {(TIM3)->DIER &= ~TIM_DIER_CC1IE;}
static inline void IGN6_TIMER_DISABLE(void)  {(TIM3)->DIER &= ~TIM_DIER_CC2IE;}
static inline void IGN7_TIMER_DISABLE(void)  {(TIM3)->DIER &= ~TIM_DIER_CC3IE;}
static inline void IGN8_TIMER_DISABLE(void)  {(TIM3)->DIER &= ~TIM_DIER_CC4IE;}

/*
 ***********************************************************************************************************
 * Auxiliares - Timer 1
 ***********************************************************************************************************
 */
#define ENABLE_BOOST_TIMER()  (TIM1)->SR = ~TIM_FLAG_CC2; (TIM1)->DIER |= TIM_DIER_CC2IE; (TIM1)->CR1 |= TIM_CR1_CEN;
#define DISABLE_BOOST_TIMER() (TIM1)->DIER &= ~TIM_DIER_CC2IE

#define ENABLE_VVT_TIMER()    (TIM1)->SR = ~TIM_FLAG_CC3; (TIM1)->DIER |= TIM_DIER_CC3IE; (TIM1)->CR1 |= TIM_CR1_CEN;
#define DISABLE_VVT_TIMER()   (TIM1)->DIER &= ~TIM_DIER_CC3IE

#define ENABLE_FAN_TIMER()    (TIM1)->SR = ~TIM_FLAG_CC1; (TIM1)->DIER |= TIM_DIER_CC1IE; (TIM1)->CR1 |= TIM_CR1_CEN;
#define DISABLE_FAN_TIMER()   (TIM1)->DIER &= ~TIM_DIER_CC1IE

#define BOOST_TIMER_COMPARE   (TIM1)->CCR2
#define BOOST_TIMER_COUNTER   (TIM1)->CNT
#define VVT_TIMER_COMPARE     (TIM1)->CCR3
#define VVT_TIMER_COUNTER     (TIM1)->CNT
#define FAN_TIMER_COMPARE     (TIM1)->CCR1
#define FAN_TIMER_COUNTER     (TIM1)->CNT

/*
 ***********************************************************************************************************
 * Idle - Timer 1 Channel 4
 ***********************************************************************************************************
 */
#define IDLE_COUNTER   (TIM1)->CNT
#define IDLE_COMPARE   (TIM1)->CCR4

#define IDLE_TIMER_ENABLE()  (TIM1)->SR = ~TIM_FLAG_CC4; (TIM1)->DIER |= TIM_DIER_CC4IE; (TIM1)->CR1 |= TIM_CR1_CEN;
#define IDLE_TIMER_DISABLE() (TIM1)->DIER &= ~TIM_DIER_CC4IE

/*
 ***********************************************************************************************************
 * Timers Externos
 ***********************************************************************************************************
 */
extern HardwareTimer Timer1;
extern HardwareTimer Timer2;
extern HardwareTimer Timer3;
extern HardwareTimer Timer4;
extern HardwareTimer Timer5;
extern HardwareTimer Timer11;

// Compatibilidade core version
#define STM32_CORE_VERSION_MAJOR 2
#define STM32_CORE_VERSION_MINOR 0

// Interrupt callbacks
void oneMSInterval(void);
void boostInterrupt(void);
void fuelSchedule1Interrupt(void);
void fuelSchedule2Interrupt(void);
void fuelSchedule3Interrupt(void);
void fuelSchedule4Interrupt(void);
#if (INJ_CHANNELS >= 5)
void fuelSchedule5Interrupt(void);
#endif
#if (INJ_CHANNELS >= 6)
void fuelSchedule6Interrupt(void);
#endif
#if (INJ_CHANNELS >= 7)
void fuelSchedule7Interrupt(void);
#endif
#if (INJ_CHANNELS >= 8)
void fuelSchedule8Interrupt(void);
#endif
void idleInterrupt(void);
void vvtInterrupt(void);
void fanInterrupt(void);
void ignitionSchedule1Interrupt(void);
void ignitionSchedule2Interrupt(void);
void ignitionSchedule3Interrupt(void);
void ignitionSchedule4Interrupt(void);
#if (IGN_CHANNELS >= 5)
void ignitionSchedule5Interrupt(void);
#endif
#if (IGN_CHANNELS >= 6)
void ignitionSchedule6Interrupt(void);
#endif
#if (IGN_CHANNELS >= 7)
void ignitionSchedule7Interrupt(void);
#endif
#if (IGN_CHANNELS >= 8)
void ignitionSchedule8Interrupt(void);
#endif

/*
 ***********************************************************************************************************
 * CAN / Serial
 ***********************************************************************************************************
 */
#define HAL_CAN_MODULE_ENABLED
#define NATIVE_CAN_AVAILABLE
#include "src/STM32_CAN/STM32_CAN.h"
extern STM32_CAN Can0;

#define secondarySerial_AVAILABLE
#define SECONDARY_SERIAL_T SerialClass

#endif // CORE_STM32
#endif // STM32CUBE_H