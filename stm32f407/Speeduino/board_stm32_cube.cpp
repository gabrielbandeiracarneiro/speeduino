#include "board_stm32_cube.h"
#include "globals.h"
#include "auxiliaries.h"
#include "idle.h"
#include "scheduler.h"
#include "timers.h"
#include "comms_secondary.h"
#include "speeduino.h"
#include "flex_fuel.h"

#if HAL_CAN_MODULE_ENABLED
// CAN1 em PD0/PD1 (ALT_2 para STM32F407)
STM32_CAN Can0 (CAN1, ALT_2, RX_SIZE_256, TX_SIZE_16);
#endif

#ifdef SD_LOGGING
// SD Card SPI - precisa definir pinos se for usar
SPIClass SD_SPI(PC12, PC11, PC10); // SPI3 padrão
#endif

// EEPROM em Flash interno (setor 10, 0x08080000)
EEPROM_Emulation_Config EmulatedEEPROMMconfig{4UL, 131072UL, 2047UL, 0x08080000UL};
InternalSTM32F4_EEPROM_Class EEPROM(EmulatedEEPROMMconfig);

HardwareTimer Timer1(TIM1);
HardwareTimer Timer2(TIM2);
HardwareTimer Timer3(TIM3);
HardwareTimer Timer4(TIM4);
HardwareTimer Timer5(TIM5);
HardwareTimer Timer11(TIM11);

#ifdef RTC_ENABLED
STM32RTC& rtc = STM32RTC::getInstance();
#endif

void initBoard()
{
    #ifndef FLASH_LENGTH
    #define FLASH_LENGTH 8192
    #endif
    delay(10);

    #ifndef HAVE_HWSERIAL2
    #define Serial2 Serial1
    #endif
    pSecondarySerial = &Serial2;

    #ifdef RTC_ENABLED
    if (rtc.isTimeSet()) {
        rtc.setClockSource(STM32RTC::LSE_CLOCK);
    }
    rtc.begin();
    #endif

    // ========================================================================
    // CONFIGURAÇÃO DOS PINOS CONFORME PINOUT DO USUÁRIO
    // ========================================================================
    
    // Entradas Analógicas
    pinMode(PIN_FUEL_PRESSURE, INPUT_ANALOG);    // PA0
    pinMode(PIN_AIN_3, INPUT_ANALOG);             // PA1
    pinMode(PIN_OIL_PRESSURE, INPUT_ANALOG);      // PA4
    pinMode(PIN_IAT, INPUT_ANALOG);               // PC0
    pinMode(PIN_TPS, INPUT_ANALOG);               // PC1
    pinMode(PIN_MAP, INPUT_ANALOG);               // PC2
    pinMode(PIN_CLT, INPUT_ANALOG);               // PC3
    pinMode(PIN_O2, INPUT_ANALOG);                // PC4
    pinMode(PIN_VBAT, INPUT_ANALOG);              // PC5
    pinMode(PIN_BARO, INPUT_ANALOG);              // PB1
    pinMode(PIN_FLEX, INPUT_ANALOG);              // PD4
    
    // Entradas Digitais / Triggers
    pinMode(PIN_AC_REQUEST, INPUT_PULLUP);        // PA2 - A/C Request
    pinMode(PIN_VSS, INPUT_PULLUP);               // PA8 - VSS
    pinMode(PIN_RPM_PRIMARY, INPUT_PULLUP);       // PC13 - RPM Primary (Crank)
    pinMode(PIN_CRANK_POS, INPUT_PULLUP);         // PE0 - Crank Position
    pinMode(PIN_CAM_POS, INPUT_PULLUP);           // PE1 - Cam Position
    
    // Injeção - Saídas
    pinMode(PIN_INJ1, OUTPUT);                    // PD12
    pinMode(PIN_INJ2, OUTPUT);                    // PD13
    pinMode(PIN_INJ3, OUTPUT);                    // PD14
    pinMode(PIN_INJ4, OUTPUT);                    // PD15
    digitalWrite(PIN_INJ1, LOW);
    digitalWrite(PIN_INJ2, LOW);
    digitalWrite(PIN_INJ3, LOW);
    digitalWrite(PIN_INJ4, LOW);
    
    // Ignição - Saídas
    pinMode(PIN_IGN1, OUTPUT);                    // PD7
    pinMode(PIN_IGN2, OUTPUT);                    // PB9
    digitalWrite(PIN_IGN1, LOW);
    digitalWrite(PIN_IGN2, LOW);
    
    // Idle Stepper
    pinMode(PIN_IDLE_ENABLE, OUTPUT);             // PE2
    pinMode(PIN_IDLE_STEP, OUTPUT);               // PE5
    pinMode(PIN_IDLE_DIR, OUTPUT);                // PE7
    digitalWrite(PIN_IDLE_ENABLE, LOW);
    digitalWrite(PIN_IDLE_STEP, LOW);
    digitalWrite(PIN_IDLE_DIR, LOW);
    
    // Saídas Auxiliares
    pinMode(PIN_FUEL_PUMP, OUTPUT);               // PE3
    pinMode(PIN_FAN, OUTPUT);                     // PE6
    pinMode(PIN_AC_COMPRESSOR, OUTPUT);           // PC6
    pinMode(PIN_RELAY1, OUTPUT);                  // PC7
    pinMode(PIN_RELAY2, OUTPUT);                  // PD3
    pinMode(PIN_RELAY3, OUTPUT);                  // PE9
    digitalWrite(PIN_FUEL_PUMP, LOW);
    digitalWrite(PIN_FAN, LOW);
    digitalWrite(PIN_AC_COMPRESSOR, LOW);
    digitalWrite(PIN_RELAY1, LOW);
    digitalWrite(PIN_RELAY2, LOW);
    digitalWrite(PIN_RELAY3, LOW);
    
    // LED
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    // Flex Fuel Sensor (GM Continental) - PD4/EXTI4
    flexFuel_Init();

    // ========================================================================
    // INICIALIZAÇÃO DOS TIMERS
    // ========================================================================
    
    // Idle - Timer 1 Channel 4
    if( (configPage6.iacAlgorithm == IAC_ALGORITHM_PWM_OL) || 
        (configPage6.iacAlgorithm == IAC_ALGORITHM_PWM_CL) || 
        (configPage6.iacAlgorithm == IAC_ALGORITHM_PWM_OLCL))
    {
        idle_pwm_max_count = (uint16_t)(MICROS_PER_SEC / (TIMER_RESOLUTION * configPage6.idleFreq * 2U));
    }
    Timer1.setMode(4, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer1.attachInterrupt(4, idleInterrupt);

    // Timer 11 - 1ms interval
    Timer11.setOverflow(1000, MICROSEC_FORMAT);
    Timer11.attachInterrupt(1, oneMSInterval);
    Timer11.resume();

    // Auxiliares - Timer 1 (Fan, Boost, VVT)
    boost_pwm_max_count = (uint16_t)(MICROS_PER_SEC / (TIMER_RESOLUTION * configPage6.boostFreq * 2U));
    vvt_pwm_max_count = (uint16_t)(MICROS_PER_SEC / (TIMER_RESOLUTION * configPage6.vvtFreq * 2U));
    fan_pwm_max_count = (uint16_t)(MICROS_PER_SEC / (TIMER_RESOLUTION * configPage6.fanFreq * 2U));

    Timer1.setMode(1, TIMER_OUTPUT_COMPARE_TOGGLE);  // Fan
    Timer1.setMode(2, TIMER_OUTPUT_COMPARE_TOGGLE);  // Boost
    Timer1.setMode(3, TIMER_OUTPUT_COMPARE_TOGGLE);  // VVT
    Timer1.attachInterrupt(1, fanInterrupt);
    Timer1.attachInterrupt(2, boostInterrupt);
    Timer1.attachInterrupt(3, vvtInterrupt);

    // Schedules - Timers com resolução 4us
    // Timer 1 - Auxiliares (já configurado acima)
    // Timer 2 - Ignição 1-4
    // Timer 4 - Injeção 1-4
    // Timer 5 - Injeção 5-8
    // Timer 3 - Ignição 5-8
    
    Timer1.setOverflow(0xFFFF, TICK_FORMAT);
    Timer2.setOverflow(0xFFFF, TICK_FORMAT);
    Timer3.setOverflow(0xFFFF, TICK_FORMAT);
    Timer4.setOverflow(0xFFFF, TICK_FORMAT);
    Timer5.setOverflow(0xFFFF, TICK_FORMAT);

    Timer1.setPrescaleFactor(((Timer1.getTimerClkFreq()/1000000) * TIMER_RESOLUTION)-1);
    Timer2.setPrescaleFactor(((Timer2.getTimerClkFreq()/1000000) * TIMER_RESOLUTION)-1);
    Timer3.setPrescaleFactor(((Timer3.getTimerClkFreq()/1000000) * TIMER_RESOLUTION)-1);
    Timer4.setPrescaleFactor(((Timer4.getTimerClkFreq()/1000000) * TIMER_RESOLUTION)-1);
    Timer5.setPrescaleFactor(((Timer5.getTimerClkFreq()/1000000) * TIMER_RESOLUTION)-1);

    // Timer 2 - Ignição 1-4 (Output Compare Toggle)
    Timer2.setMode(1, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer2.setMode(2, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer2.setMode(3, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer2.setMode(4, TIMER_OUTPUT_COMPARE_TOGGLE);

    // Timer 4 - Injeção 1-4
    Timer4.setMode(1, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer4.setMode(2, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer4.setMode(3, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer4.setMode(4, TIMER_OUTPUT_COMPARE_TOGGLE);

    // Timer 5 - Injeção 5-8
    Timer5.setMode(1, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer5.setMode(2, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer5.setMode(3, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer5.setMode(4, TIMER_OUTPUT_COMPARE_TOGGLE);

    // Timer 3 - Ignição 5-8
    Timer3.setMode(1, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer3.setMode(2, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer3.setMode(3, TIMER_OUTPUT_COMPARE_TOGGLE);
    Timer3.setMode(4, TIMER_OUTPUT_COMPARE_TOGGLE);

    // Attach Interrupts - Injeção (Timer 4)
    Timer4.attachInterrupt(1, fuelSchedule1Interrupt);
    Timer4.attachInterrupt(2, fuelSchedule2Interrupt);
    Timer4.attachInterrupt(3, fuelSchedule3Interrupt);
    Timer4.attachInterrupt(4, fuelSchedule4Interrupt);

    #if (INJ_CHANNELS >= 5)
    Timer5.attachInterrupt(1, fuelSchedule5Interrupt);
    #endif
    #if (INJ_CHANNELS >= 6)
    Timer5.attachInterrupt(2, fuelSchedule6Interrupt);
    #endif
    #if (INJ_CHANNELS >= 7)
    Timer5.attachInterrupt(3, fuelSchedule7Interrupt);
    #endif
    #if (INJ_CHANNELS >= 8)
    Timer5.attachInterrupt(4, fuelSchedule8Interrupt);
    #endif

    // Attach Interrupts - Ignição (Timer 2)
    Timer2.attachInterrupt(1, ignitionSchedule1Interrupt);
    Timer2.attachInterrupt(2, ignitionSchedule2Interrupt);
    Timer2.attachInterrupt(3, ignitionSchedule3Interrupt);
    Timer2.attachInterrupt(4, ignitionSchedule4Interrupt);

    #if (IGN_CHANNELS >= 5)
    Timer3.attachInterrupt(1, ignitionSchedule5Interrupt);
    #endif
    #if (IGN_CHANNELS >= 6)
    Timer3.attachInterrupt(2, ignitionSchedule6Interrupt);
    #endif
    #if (IGN_CHANNELS >= 7)
    Timer3.attachInterrupt(3, ignitionSchedule7Interrupt);
    #endif
    #if (IGN_CHANNELS >= 8)
    Timer3.attachInterrupt(4, ignitionSchedule8Interrupt);
    #endif
}

uint16_t freeRam()
{
    uint32_t stackTop = (uint32_t)&stackTop;
    void *hTop = malloc(1);
    uint32_t heapTop = (uint32_t)hTop;
    free(hTop);
    uint32_t freeRam = stackTop - heapTop;
    return (freeRam > 0xFFFF) ? 0xFFFF : (uint16_t)freeRam;
}

void doSystemReset(void)
{
    __disable_irq();
    NVIC_SystemReset();
}

void jumpToBootloader(void)
{
    HAL_RCC_DeInit();
    HAL_DeInit();
    SysTick->VAL = SysTick->LOAD = SysTick->CTRL = 0;
    SYSCFG->MEMRMP = 0x01;

    const uint32_t DFU_addr = 0x1FFF0000;
    asm volatile (
        "ldr r0, [%[DFU_addr], #0]   \n\t"
        "msr msp, r0            \n\t"
        "ldr r0, [%[DFU_addr], #4]   \n\t"
        "dsb                    \n\t"
        "isb                    \n\t"
        "bx r0                  \n\t"
        : : [DFU_addr] "l" (DFU_addr) : "r0"
    );
    __builtin_unreachable();
}

// Interrupt callback wrappers
void oneMSInterval(void) { oneMSInterval(); }
void boostInterrupt(void) { boostInterrupt(); }
void fuelSchedule1Interrupt(void) { fuelSchedule1Interrupt(); }
void fuelSchedule2Interrupt(void) { fuelSchedule2Interrupt(); }
void fuelSchedule3Interrupt(void) { fuelSchedule3Interrupt(); }
void fuelSchedule4Interrupt(void) { fuelSchedule4Interrupt(); }
#if (INJ_CHANNELS >= 5)
void fuelSchedule5Interrupt(void) { fuelSchedule5Interrupt(); }
#endif
#if (INJ_CHANNELS >= 6)
void fuelSchedule6Interrupt(void) { fuelSchedule6Interrupt(); }
#endif
#if (INJ_CHANNELS >= 7)
void fuelSchedule7Interrupt(void) { fuelSchedule7Interrupt(); }
#endif
#if (INJ_CHANNELS >= 8)
void fuelSchedule8Interrupt(void) { fuelSchedule8Interrupt(); }
#endif
void idleInterrupt(void) { idleInterrupt(); }
void vvtInterrupt(void) { vvtInterrupt(); }
void fanInterrupt(void) { fanInterrupt(); }
void ignitionSchedule1Interrupt(void) { ignitionSchedule1Interrupt(); }
void ignitionSchedule2Interrupt(void) { ignitionSchedule2Interrupt(); }
void ignitionSchedule3Interrupt(void) { ignitionSchedule3Interrupt(); }
void ignitionSchedule4Interrupt(void) { ignitionSchedule4Interrupt(); }
#if (IGN_CHANNELS >= 5)
void ignitionSchedule5Interrupt(void) { ignitionSchedule5Interrupt(); }
#endif
#if (IGN_CHANNELS >= 6)
void ignitionSchedule6Interrupt(void) { ignitionSchedule6Interrupt(); }
#endif
#if (IGN_CHANNELS >= 7)
void ignitionSchedule7Interrupt(void) { ignitionSchedule7Interrupt(); }
#endif
#if (IGN_CHANNELS >= 8)
void ignitionSchedule8Interrupt(void) { ignitionSchedule8Interrupt(); }
#endif