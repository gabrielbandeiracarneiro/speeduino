#include "speeduino.h"
#include "stm32f4xx_hal.h"

/* ============================================================================
 * External HAL Handles (from main.c)
 * ============================================================================ */
extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;
extern ADC_HandleTypeDef hadc3;
extern CAN_HandleTypeDef hcan1;
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c2;
extern RTC_HandleTypeDef hrtc;
extern SPI_HandleTypeDef hspi1;
extern SPI_HandleTypeDef hspi2;
extern SPI_HandleTypeDef hspi3;
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim6;
extern TIM_HandleTypeDef htim7;
extern TIM_HandleTypeDef htim8;
extern TIM_HandleTypeDef htim9;
extern TIM_HandleTypeDef htim10;
extern TIM_HandleTypeDef htim11;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart5;

/* ============================================================================
 * Global Variables
 * ============================================================================ */
volatile uint32_t g_micros_counter = 0;
volatile uint32_t g_millis_counter = 0;

/* HardwareTimer Instances */
HardwareTimer Timer1 = { &htim1, 0, NULL, NULL };
HardwareTimer Timer2 = { &htim2, 0, NULL, NULL };
HardwareTimer Timer3 = { &htim3, 0, NULL, NULL };
HardwareTimer Timer4 = { &htim4, 0, NULL, NULL };
HardwareTimer Timer5 = { &htim5, 0, NULL, NULL };
HardwareTimer Timer11 = { &htim11, 0, NULL, NULL };

/* SPI Instances */
SPIClass SPI = { &hspi1, 0, 0, 0 };
SPIClass SPI_for_flash = { &hspi1, 0, 0, 0 };
SPIClass SD_SPI = { &hspi3, 0, 0, 0 };

/* Serial Instances */
SerialClass Speeduino_Serial1 = { &huart1, {0}, {0}, 0, 0, 0, 0 };
SerialClass Speeduino_Serial2 = { &huart2, {0}, {0}, 0, 0, 0, 0 };
SerialClass Speeduino_Serial3 = { &huart3, {0}, {0}, 0, 0, 0, 0 };
SerialClass Speeduino_Serial4 = { &huart4, {0}, {0}, 0, 0, 0, 0 };
SerialClass Speeduino_Serial5 = { &huart5, {0}, {0}, 0, 0, 0, 0 };

/* RTC Instance */
STM32RTC rtc = { &hrtc };

/* ============================================================================
 * Pin Number Definitions (matching speeduino.h)
 * ============================================================================ */
#define PA0  0   #define PA1  1   #define PA2  2   #define PA3  3
#define PA4  4   #define PA5  5   #define PA6  6   #define PA7  7
#define PA8  8   #define PA9  9   #define PA10 10  #define PA11 11
#define PA12 12  #define PA13 13  #define PA14 14  #define PA15 15

#define PB0  16  #define PB1  17  #define PB2  18  #define PB3  19
#define PB4  20  #define PB5  21  #define PB6  22  #define PB7  23
#define PB8  24  #define PB9  25  #define PB10 26  #define PB11 27
#define PB12 28  #define PB13 29  #define PB14 30  #define PB15 31

#define PC0  32  #define PC1  33  #define PC2  34  #define PC3  35
#define PC4  36  #define PC5  37  #define PC6  38  #define PC7  39
#define PC8  40  #define PC9  41  #define PC10 42  #define PC11 43
#define PC12 44  #define PC13 45  #define PC14 46  #define PC15 47

#define PD0  48  #define PD1  49  #define PD2  50  #define PD3  51
#define PD4  52  #define PD5  53  #define PD6  54  #define PD7  55
#define PD8  56  #define PD9  57  #define PD10 58  #define PD11 59
#define PD12 60  #define PD13 61  #define PD14 62  #define PD15 63

#define PE0  64  #define PE1  65  #define PE2  66  #define PE3  67
#define PE4  68  #define PE5  69  #define PE6  70  #define PE7  71
#define PE8  72  #define PE9  73  #define PE10 74  #define PE11 75
#define PE12 76  #define PE13 77  #define PE14 78  #define PE15 79

#define PH0  80  #define PH1  81

static GPIO_TypeDef* pinToPort(uint32_t pin)
{
    if (pin <= 15) return GPIOA;
    if (pin <= 31) return GPIOB;
    if (pin <= 47) return GPIOC;
    if (pin <= 63) return GPIOD;
    if (pin <= 79) return GPIOE;
    if (pin <= 81) return GPIOH;
    return NULL;
}

static uint16_t pinToBit(uint32_t pin)
{
    return 1U << (pin & 0xF);
}

/* ============================================================================
 * ADC Channel Mapping for Custom Pinout
 * STM32F407 ADC Channels:
 * ADC1: PA0=CH0, PA1=CH1, PA2=CH2, PA3=CH3, PA4=CH4, PA5=CH5, PA6=CH6, PA7=CH7, PB0=CH8, PB1=CH9, PC0=CH10, PC1=CH11, PC2=CH12, PC3=CH13, PC4=CH14, PC5=CH15
 * ADC2: Same pins as ADC1
 * ADC3: Same pins as ADC1
 * ============================================================================ */
static uint32_t pinToADCChannel(uint32_t pin)
{
    switch (pin) {
        // ADC1 Channels
        case PA0: return ADC_CHANNEL_0;   // Fuel Pressure
        case PA1: return ADC_CHANNEL_1;   // AIN_3
        case PA4: return ADC_CHANNEL_4;   // Oil Pressure
        case PC0: return ADC_CHANNEL_10;  // IAT
        case PC1: return ADC_CHANNEL_11;  // TPS
        case PC2: return ADC_CHANNEL_12;  // MAP
        case PC3: return ADC_CHANNEL_13;  // CLT
        case PC4: return ADC_CHANNEL_14;  // O2
        case PC5: return ADC_CHANNEL_15;  // Vbat
        case PA7: return ADC_CHANNEL_7;   // LED/Spare
        
        // ADC2 Channels (PB1 = CH9 on ADC2)
        case PB1: return ADC_CHANNEL_9 | 0x100;  // Baro - flag 0x100 means use ADC2
        
        // Flex Fuel é PWM/Frequência no PD4 (EXTI4), NÃO é ADC!
        // Removido do mapeamento ADC
        
        default: return 0xFFFFFFFF;
    }
}

/* ============================================================================
 * Arduino-compatible GPIO Functions
 * ============================================================================ */
void pinMode(uint32_t pin, uint32_t mode)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_TypeDef* port = pinToPort(pin);
    uint16_t bit = pinToBit(pin);

    if (!port) return;

    GPIO_InitStruct.Pin = bit;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;

    switch (mode) {
        case INPUT:
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            break;
        case INPUT_PULLUP:
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            GPIO_InitStruct.Pull = GPIO_PULLUP;
            break;
        case INPUT_PULLDOWN:
            GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
            GPIO_InitStruct.Pull = GPIO_PULLDOWN;
            break;
        case INPUT_ANALOG:
            GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
            break;
        case OUTPUT:
        default:
            GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
            break;
    }

    HAL_GPIO_Init(port, &GPIO_InitStruct);
}

void digitalWrite(uint32_t pin, uint32_t val)
{
    GPIO_TypeDef* port = pinToPort(pin);
    uint16_t bit = pinToBit(pin);
    if (port) {
        HAL_GPIO_WritePin(port, bit, val ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

int digitalRead(uint32_t pin)
{
    GPIO_TypeDef* port = pinToPort(pin);
    uint16_t bit = pinToBit(pin);
    if (port) {
        return HAL_GPIO_ReadPin(port, bit) == GPIO_PIN_SET ? HIGH : LOW;
    }
    return LOW;
}

/* ============================================================================
 * Analog Functions
 * ============================================================================ */
int analogRead(uint32_t pin)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint32_t ch = pinToADCChannel(pin);
    
    if (ch == 0xFFFFFFFF) return 0;

    ADC_HandleTypeDef* hadc = &hadc1;
    uint32_t channel = ch & 0xFF;
    
    // Check if using ADC2 (flag 0x100)
    if (ch & 0x100) {
        hadc = &hadc2;
    }

    sConfig.Channel = channel;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    if (HAL_ADC_ConfigChannel(hadc, &sConfig) != HAL_OK) return 0;

    HAL_ADC_Start(hadc);
    if (HAL_ADC_PollForConversion(hadc, 10) != HAL_OK) return 0;
    uint32_t val = HAL_ADC_GetValue(hadc);
    HAL_ADC_Stop(hadc);

    return (int)val;
}

void analogWrite(uint32_t pin, int val)
{
    (void)pin;
    (void)val;
}

/* ============================================================================
 * Time Functions
 * ============================================================================ */
uint32_t micros(void)
{
    return g_micros_counter + (htim6.Instance->CNT * 4);
}

uint32_t millis(void)
{
    return g_millis_counter;
}

void delay(uint32_t ms)
{
    uint32_t start = millis();
    while ((millis() - start) < ms) {
        __NOP();
    }
}

void delayMicroseconds(uint32_t us)
{
    uint32_t start = micros();
    while ((micros() - start) < us) {
        __NOP();
    }
}

/* ============================================================================
 * HardwareTimer Implementation
 * ============================================================================ */
void HardwareTimer_Init(HardwareTimer* timer, TIM_HandleTypeDef* htim)
{
    timer->htim = htim;
    timer->channel = 0;
    timer->callback = NULL;
    timer->userData = NULL;
}

void HardwareTimer_setOverflow(HardwareTimer* timer, uint32_t overflow, uint32_t format)
{
    if (timer->htim) {
        timer->htim->Init.Period = overflow - 1;
        HAL_TIM_Base_Init(timer->htim);
    }
}

void HardwareTimer_setPrescaleFactor(HardwareTimer* timer, uint32_t factor)
{
    if (timer->htim) {
        timer->htim->Init.Prescaler = factor - 1;
        HAL_TIM_Base_Init(timer->htim);
    }
}

void HardwareTimer_setMode(HardwareTimer* timer, uint32_t channel, uint32_t mode)
{
    TIM_OC_InitTypeDef sConfigOC = {0};

    if (!timer->htim) return;

    timer->channel = channel;

    switch (mode) {
        case TIMER_OUTPUT_COMPARE:
            sConfigOC.OCMode = TIM_OCMODE_TIMING;
            sConfigOC.Pulse = 0;
            sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
            sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
            break;
        case TIMER_OUTPUT_COMPARE_TOGGLE:
            sConfigOC.OCMode = TIM_OCMODE_TOGGLE;
            sConfigOC.Pulse = 0;
            sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
            sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
            break;
        case TIMER_PWM:
            sConfigOC.OCMode = TIM_OCMODE_PWM1;
            sConfigOC.Pulse = 0;
            sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
            sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
            break;
        default:
            return;
    }

    HAL_TIM_OC_ConfigChannel(timer->htim, &sConfigOC, channel);
}

void HardwareTimer_attachInterrupt(HardwareTimer* timer, uint32_t channel, void (*callback)(void*))
{
    if (!timer->htim) return;

    timer->channel = channel;
    timer->callback = callback;
    timer->userData = timer;

    HAL_TIM_OC_Start_IT(timer->htim, channel);
}

void HardwareTimer_resume(HardwareTimer* timer)
{
    if (timer->htim) {
        HAL_TIM_Base_Start(timer->htim);
        if (timer->channel) {
            HAL_TIM_OC_Start(timer->htim, timer->channel);
        }
    }
}

void HardwareTimer_pause(HardwareTimer* timer)
{
    if (timer->htim) {
        HAL_TIM_Base_Stop(timer->htim);
        if (timer->channel) {
            HAL_TIM_OC_Stop(timer->htim, timer->channel);
        }
    }
}

uint32_t HardwareTimer_getTimerClkFreq(HardwareTimer* timer)
{
    if (timer->htim) {
        return HAL_RCC_GetPCLK1Freq() * 2; // 84MHz
    }
    return 84000000;
}

/* ============================================================================
 * SPI Implementation
 * ============================================================================ */
void SPIClass_begin(SPIClass* spi)
{
    if (spi->hspi) HAL_SPI_Init(spi->hspi);
}

void SPIClass_end(SPIClass* spi)
{
    if (spi->hspi) HAL_SPI_DeInit(spi->hspi);
}

void SPIClass_setBitOrder(SPIClass* spi, uint32_t order) { (void)spi; (void)order; }
void SPIClass_setDataMode(SPIClass* spi, uint32_t mode) { (void)spi; (void)mode; }
void SPIClass_setClockDivider(SPIClass* spi, uint32_t divider) { (void)spi; (void)divider; }

uint8_t SPIClass_transfer(SPIClass* spi, uint8_t data)
{
    uint8_t rx = 0;
    if (spi->hspi) HAL_SPI_TransmitReceive(spi->hspi, &data, &rx, 1, 100);
    return rx;
}

void SPIClass_transferBuffer(SPIClass* spi, uint8_t* tx, uint8_t* rx, uint16_t len)
{
    if (spi->hspi) HAL_SPI_TransmitReceive(spi->hspi, tx, rx, len, 1000);
}

/* ============================================================================
 * Serial Implementation
 * ============================================================================ */
void SerialClass_begin(SerialClass* serial, uint32_t baud)
{
    if (serial->huart) {
        serial->huart->Init.BaudRate = baud;
        HAL_UART_Init(serial->huart);
        HAL_UART_Receive_IT(serial->huart, &serial->rx_buffer[serial->rx_head], 1);
    }
}

void SerialClass_end(SerialClass* serial)
{
    if (serial->huart) HAL_UART_DeInit(serial->huart);
}

int SerialClass_available(SerialClass* serial)
{
    if (serial->rx_head >= serial->rx_tail) return serial->rx_head - serial->rx_tail;
    return SERIAL_RX_BUFFER_SIZE - serial->rx_tail + serial->rx_head;
}

int SerialClass_read(SerialClass* serial)
{
    if (SerialClass_available(serial) == 0) return -1;
    int c = serial->rx_buffer[serial->rx_tail];
    serial->rx_tail = (serial->rx_tail + 1) % SERIAL_RX_BUFFER_SIZE;
    return c;
}

size_t SerialClass_write(SerialClass* serial, uint8_t c)
{
    if (serial->huart) { HAL_UART_Transmit(serial->huart, &c, 1, 100); return 1; }
    return 0;
}

int SerialClass_peek(SerialClass* serial)
{
    if (SerialClass_available(serial) == 0) return -1;
    return serial->rx_buffer[serial->rx_tail];
}

void SerialClass_flush(SerialClass* serial)
{
    while (SerialClass_available(serial) > 0) SerialClass_read(serial);
}

/* ============================================================================
 * RTC Implementation
 * ============================================================================ */
void STM32RTC_begin(STM32RTC* rtc_obj) { if (rtc_obj->hrtc) HAL_RTC_Init(rtc_obj->hrtc); }
void STM32RTC_setClockSource(STM32RTC* rtc_obj, uint32_t source) { (void)rtc_obj; (void)source; }
bool STM32RTC_isTimeSet(STM32RTC* rtc_obj) { (void)rtc_obj; return false; }
uint32_t STM32RTC_getEpoch(STM32RTC* rtc_obj) { (void)rtc_obj; return 0; }
void STM32RTC_setEpoch(STM32RTC* rtc_obj, uint32_t epoch) { (void)rtc_obj; (void)epoch; }

/* ============================================================================
 * EEPROM Implementation (Internal Flash Sector 10)
 * ============================================================================ */
#define FLASH_EEPROM_START_ADDR 0x08080000
#define FLASH_EEPROM_SIZE       4096

uint8_t EEPROM_read(int idx)
{
    if (idx < 0 || idx >= FLASH_EEPROM_SIZE) return 0;
    return *(__IO uint8_t*)(FLASH_EEPROM_START_ADDR + idx);
}

void EEPROM_write(int idx, uint8_t val)
{
    if (idx < 0 || idx >= FLASH_EEPROM_SIZE) return;
    HAL_FLASH_Unlock();
    FLASH_Erase_Sector(FLASH_SECTOR_10, FLASH_VOLTAGE_RANGE_3);
    HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, FLASH_EEPROM_START_ADDR + idx, val);
    HAL_FLASH_Lock();
}

void EEPROM_update(int idx, uint8_t val) { if (EEPROM_read(idx) != val) EEPROM_write(idx, val); }
int EEPROM_length(void) { return FLASH_EEPROM_SIZE; }
void EEPROM_clear(void) { HAL_FLASH_Unlock(); FLASH_Erase_Sector(FLASH_SECTOR_10, FLASH_VOLTAGE_RANGE_3); HAL_FLASH_Lock(); }

/* ============================================================================
 * Watchdog
 * ============================================================================ */
void watchdog_init(uint32_t timeout_ms) { (void)timeout_ms; }
void watchdog_kick(void) {}
void watchdog_update(void) {}

/* ============================================================================
 * Board Initialization
 * ============================================================================ */
void initBoard(void)
{
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    HardwareTimer_Init(&Timer1, &htim1);
    HardwareTimer_Init(&Timer2, &htim2);
    HardwareTimer_Init(&Timer3, &htim3);
    HardwareTimer_Init(&Timer4, &htim4);
    HardwareTimer_Init(&Timer5, &htim5);
    HardwareTimer_Init(&Timer11, &htim11);

    SPIClass_begin(&SPI);
    SPIClass_begin(&SPI_for_flash);
    SPIClass_begin(&SD_SPI);

    SerialClass_begin(&Speeduino_Serial1, 115200);
    SerialClass_begin(&Speeduino_Serial2, 115200);
    SerialClass_begin(&Speeduino_Serial3, 115200);
    SerialClass_begin(&Speeduino_Serial4, 115200);
    SerialClass_begin(&Speeduino_Serial5, 115200);

    STM32RTC_begin(&rtc);
}

uint16_t freeRam(void)
{
    extern char _end;
    extern char __stack_top;
    return (uint16_t)(&__stack_top - &_end);
}

void doSystemReset(void) { NVIC_SystemReset(); }

void jumpToBootloader(void)
{
    HAL_RCC_DeInit(); HAL_DeInit();
    SysTick->VAL = SysTick->LOAD = SysTick->CTRL = 0;
    SYSCFG->MEMRMP = 0x01;
    const uint32_t DFU_addr = 0x1FFF0000;
    asm volatile ("ldr r0, [%[DFU_addr], #0] \n\t msr msp, r0 \n\t ldr r0, [%[DFU_addr], #4] \n\t dsb \n\t isb \n\t bx r0 \n\t" : : [DFU_addr] "l" (DFU_addr) : "r0");
    __builtin_unreachable();
}

/* ============================================================================
 * Speeduino Main Functions
 * ============================================================================ */
void Speeduino_Init(void) { initBoard(); }
void Speeduino_Loop(void) { /* implemented in speeduino_main.c */ }

void Speeduino_1ms_Timer_Handler(void)
{
    g_millis_counter++;
    g_micros_counter += 1000;
}

void SysTick_Speeduino_Handler(void) { g_micros_counter += 1; }

/* HAL Callback Implementations */
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim == &htim1 && Timer1.callback) Timer1.callback(Timer1.userData);
    else if (htim == &htim2 && Timer2.callback) Timer2.callback(Timer2.userData);
    else if (htim == &htim3 && Timer3.callback) Timer3.callback(Timer3.userData);
    else if (htim == &htim4 && Timer4.callback) Timer4.callback(Timer4.userData);
    else if (htim == &htim5 && Timer5.callback) Timer5.callback(Timer5.userData);
    else if (htim == &htim11 && Timer11.callback) Timer11.callback(Timer11.userData);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart == &huart1) {
        Speeduino_Serial1.rx_head = (Speeduino_Serial1.rx_head + 1) % SERIAL_RX_BUFFER_SIZE;
        HAL_UART_Receive_IT(&huart1, &Speeduino_Serial1.rx_buffer[Speeduino_Serial1.rx_head], 1);
    } else if (huart == &huart2) {
        Speeduino_Serial2.rx_head = (Speeduino_Serial2.rx_head + 1) % SERIAL_RX_BUFFER_SIZE;
        HAL_UART_Receive_IT(&huart2, &Speeduino_Serial2.rx_buffer[Speeduino_Serial2.rx_head], 1);
    } else if (huart == &huart3) {
        Speeduino_Serial3.rx_head = (Speeduino_Serial3.rx_head + 1) % SERIAL_RX_BUFFER_SIZE;
        HAL_UART_Receive_IT(&huart3, &Speeduino_Serial3.rx_buffer[Speeduino_Serial3.rx_head], 1);
    } else if (huart == &huart4) {
        Speeduino_Serial4.rx_head = (Speeduino_Serial4.rx_head + 1) % SERIAL_RX_BUFFER_SIZE;
        HAL_UART_Receive_IT(&huart4, &Speeduino_Serial4.rx_buffer[Speeduino_Serial4.rx_head], 1);
    } else if (huart == &huart5) {
        Speeduino_Serial5.rx_head = (Speeduino_Serial5.rx_head + 1) % SERIAL_RX_BUFFER_SIZE;
        HAL_UART_Receive_IT(&huart5, &Speeduino_Serial5.rx_buffer[Speeduino_Serial5.rx_head], 1);
    }
}