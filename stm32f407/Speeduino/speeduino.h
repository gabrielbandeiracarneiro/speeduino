#ifndef SPEEDUINO_H
#define SPEEDUINO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

/* ============================================================================
 * Configuration Constants
 * ============================================================================ */
#define INJ_CHANNELS 8
#define IGN_CHANNELS 8
#define USE_LIBDIVIDE
#define ENABLE_HWSERIAL2
#define ENABLE_HWSERIAL3
#define USBCON
#define USBD_USE_CDC
#define SERIAL_TX_BUFFER_SIZE 128
#define SERIAL_RX_BUFFER_SIZE 128
#define SD_LOGGING
#define HAL_CAN_MODULE_ENABLED

#define CORE_STM32
#define STM32F407xx
#define BOARD_MAX_DIGITAL_PINS 75
#define BOARD_MAX_IO_PINS 75
#define STM32CUBEIDE

/* ============================================================================
 * Type Definitions
 * ============================================================================ */
typedef uint32_t PORT_TYPE;
typedef uint32_t PINMASK_TYPE;
typedef uint16_t COMPARE_TYPE;
typedef uint16_t COUNTER_TYPE;

#ifndef word
#define word(h, l) ((h << 8) | l)
#endif

/* ============================================================================
 * PIN DEFINITIONS - MAPEAMENTO EXATO DO USUÁRIO
 * ============================================================================ */

// Entradas Analógicas
#define PIN_FUEL_PRESSURE     PA0   // ADC1_IN0  - Pressão combustível
#define PIN_AIN_3             PA1   // ADC1_IN1  - AIN_3
#define PIN_OIL_PRESSURE      PA4   // ADC1_IN4  - Pressão óleo
#define PIN_IAT               PC0   // ADC1_IN10 - Temp ar admissão
#define PIN_TPS               PC1   // ADC1_IN11 - TPS
#define PIN_MAP               PC2   // ADC1_IN12 - MAP
#define PIN_CLT               PC3   // ADC1_IN13 - CLT
#define PIN_O2                PC4   // ADC1_IN14 - O2
#define PIN_VBAT              PC5   // ADC1_IN15 - Vbat
#define PIN_BARO              PB1   // ADC2_IN9  - Baro
#define PIN_FLEX              PD4   // ADC2_IN?  - Flex fuel

// Entradas Digitais / Triggers
#define PIN_AC_REQUEST        PA2   // GPIO      - A/C Request
#define PIN_VSS               PA8   // GPIO/EXTI - Vehicle Speed Sensor
#define PIN_RPM_PRIMARY       PC13  // GPIO/EXTI - RPM Primary (Crank)
#define PIN_CRANK_POS         PE0   // GPIO/EXTI - Crank Position (Rotação)
#define PIN_CAM_POS           PE1   // GPIO/EXTI - Cam Position (Fase)

// Injeção
#define PIN_INJ1              PD12  // TIM4_CH1  - Inj 1
#define PIN_INJ2              PD13  // TIM4_CH2  - Inj 2
#define PIN_INJ3              PD14  // TIM4_CH3  - Inj 3
#define PIN_INJ4              PD15  // TIM4_CH4  - Inj 4

// Ignição
#define PIN_IGN1              PD7   // GPIO      - Ign 1
#define PIN_IGN2              PB9   // GPIO/TIM4 - Ign 2

// Idle Stepper
#define PIN_IDLE_ENABLE       PE2   // GPIO      - Enable
#define PIN_IDLE_STEP         PE5   // GPIO/TIM9 - Step
#define PIN_IDLE_DIR          PE7   // GPIO      - Dir

// Serial
#define PIN_SERIAL_TX         PA9   // USART1_TX
#define PIN_SERIAL_RX         PA10  // USART1_RX

// CAN
#define PIN_CAN_RX            PD0   // CAN1_RX
#define PIN_CAN_TX            PD1   // CAN1_TX

// Saídas Auxiliares
#define PIN_FUEL_PUMP         PE3   // GPIO      - Bomba
#define PIN_FAN               PE6   // GPIO/TIM9 - Ventoinha
#define PIN_AC_COMPRESSOR     PC6   // GPIO      - Compressor A/C
#define PIN_RELAY1            PC7   // GPIO      - Relé 1
#define PIN_RELAY2            PD3   // GPIO      - Relé 2
#define PIN_RELAY3            PE9   // GPIO      - Relé 3

// LED
#define LED_BUILTIN           PA7

/* ============================================================================
 * Timer Resolution
 * ============================================================================ */
#define TIMER_RESOLUTION 4

/* ============================================================================
 * Macros for Port Manipulation
 * ============================================================================ */
#define digitalPinToPort(pin)       (GPIO_TypeDef*)(GPIOA_BASE + ((pin) >> 4) * 0x400)
#define digitalPinToBitMask(pin)    (1U << ((pin) & 0xF))

/* ============================================================================
 * Arduino-compatible API
 * ============================================================================ */
#define INPUT               0x00
#define OUTPUT              0x01
#define INPUT_PULLUP        0x02
#define INPUT_PULLDOWN      0x03
#define INPUT_ANALOG        0x04
#define HIGH                0x1
#define LOW                 0x0

void pinMode(uint32_t pin, uint32_t mode);
void digitalWrite(uint32_t pin, uint32_t val);
int digitalRead(uint32_t pin);
void analogWrite(uint32_t pin, int val);
int analogRead(uint32_t pin);
uint32_t micros(void);
uint32_t millis(void);
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);

#define noInterrupts() __disable_irq()
#define interrupts() __enable_irq()

/* Serial */
#define Serial     Speeduino_Serial1
#define Serial1    Speeduino_Serial1
#define Serial2    Speeduino_Serial2
#define Serial3    Speeduino_Serial3
#define Serial4    Speeduino_Serial4
#define Serial5    Speeduino_Serial5

/* ============================================================================
 * HardwareTimer Abstraction
 * ============================================================================ */
typedef struct {
    TIM_HandleTypeDef* htim;
    uint32_t channel;
    void (*callback)(void*);
    void* userData;
} HardwareTimer;

extern HardwareTimer Timer1;
extern HardwareTimer Timer2;
extern HardwareTimer Timer3;
extern HardwareTimer Timer4;
extern HardwareTimer Timer5;
extern HardwareTimer Timer11;

void HardwareTimer_Init(HardwareTimer* timer, TIM_HandleTypeDef* htim);
void HardwareTimer_setOverflow(HardwareTimer* timer, uint32_t overflow, uint32_t format);
void HardwareTimer_setPrescaleFactor(HardwareTimer* timer, uint32_t factor);
void HardwareTimer_setMode(HardwareTimer* timer, uint32_t channel, uint32_t mode);
void HardwareTimer_attachInterrupt(HardwareTimer* timer, uint32_t channel, void (*callback)(void*));
void HardwareTimer_resume(HardwareTimer* timer);
void HardwareTimer_pause(HardwareTimer* timer);
uint32_t HardwareTimer_getTimerClkFreq(HardwareTimer* timer);

#define TIMER_OUTPUT_COMPARE        1
#define TIMER_OUTPUT_COMPARE_TOGGLE 2
#define TIMER_PWM                   3
#define TIMER_INPUT_CAPTURE         4

#define MICROSEC_FORMAT 1
#define TICK_FORMAT     2

/* ============================================================================
 * SPI Class Abstraction
 * ============================================================================ */
typedef struct {
    SPI_HandleTypeDef* hspi;
    uint32_t mosi_pin;
    uint32_t miso_pin;
    uint32_t sck_pin;
} SPIClass;

extern SPIClass SPI;
extern SPIClass SPI_for_flash;
extern SPIClass SD_SPI;

void SPIClass_begin(SPIClass* spi);
void SPIClass_end(SPIClass* spi);
void SPIClass_setBitOrder(SPIClass* spi, uint32_t order);
void SPIClass_setDataMode(SPIClass* spi, uint32_t mode);
void SPIClass_setClockDivider(SPIClass* spi, uint32_t divider);
uint8_t SPIClass_transfer(SPIClass* spi, uint8_t data);
void SPIClass_transferBuffer(SPIClass* spi, uint8_t* tx, uint8_t* rx, uint16_t len);

/* ============================================================================
 * Serial/UART Abstraction
 * ============================================================================ */
typedef struct {
    UART_HandleTypeDef* huart;
    uint8_t rx_buffer[SERIAL_RX_BUFFER_SIZE];
    uint8_t tx_buffer[SERIAL_TX_BUFFER_SIZE];
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    volatile uint16_t tx_head;
    volatile uint16_t tx_tail;
} SerialClass;

extern SerialClass Speeduino_Serial1;
extern SerialClass Speeduino_Serial2;
extern SerialClass Speeduino_Serial3;
extern SerialClass Speeduino_Serial4;
extern SerialClass Speeduino_Serial5;

void SerialClass_begin(SerialClass* serial, uint32_t baud);
void SerialClass_end(SerialClass* serial);
int SerialClass_available(SerialClass* serial);
int SerialClass_read(SerialClass* serial);
size_t SerialClass_write(SerialClass* serial, uint8_t c);
int SerialClass_peek(SerialClass* serial);
void SerialClass_flush(SerialClass* serial);

/* ============================================================================
 * CAN Abstraction
 * ============================================================================ */
#include "src/STM32_CAN/STM32_CAN.h"

/* ============================================================================
 * RTC Abstraction
 * ============================================================================ */
typedef struct {
    RTC_HandleTypeDef* hrtc;
} STM32RTC;

extern STM32RTC rtc;

void STM32RTC_begin(STM32RTC* rtc);
void STM32RTC_setClockSource(STM32RTC* rtc, uint32_t source);
bool STM32RTC_isTimeSet(STM32RTC* rtc);
uint32_t STM32RTC_getEpoch(STM32RTC* rtc);
void STM32RTC_setEpoch(STM32RTC* rtc, uint32_t epoch);

#define STM32RTC_LSE_CLOCK 0
#define STM32RTC_LSI_CLOCK 1

/* ============================================================================
 * EEPROM Abstraction
 * ============================================================================ */
#define EEPROM_LENGTH 4096

uint8_t EEPROM_read(int idx);
void EEPROM_write(int idx, uint8_t val);
void EEPROM_update(int idx, uint8_t val);
int EEPROM_length(void);
void EEPROM_clear(void);

/* ============================================================================
 * Watchdog
 * ============================================================================ */
void watchdog_init(uint32_t timeout_ms);
void watchdog_kick(void);
void watchdog_update(void);

/* ============================================================================
 * Board Initialization
 * ============================================================================ */
void initBoard(void);
uint16_t freeRam(void);
void doSystemReset(void);
void jumpToBootloader(void);

/* ============================================================================
 * Flex Fuel Functions
 * ============================================================================ */
void flexFuel_Init(void);
void flexFuel_Process1Hz(void);
void FLEX_FUEL_EXTI_Handler(void);

/* ============================================================================
 * Main Speeduino Functions
 * ============================================================================ */
void Speeduino_Init(void);
void Speeduino_Loop(void);
void Speeduino_1ms_Timer_Handler(void);
void SysTick_Speeduino_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* SPEEDUINO_H */