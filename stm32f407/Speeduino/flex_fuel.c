/**
 * @file flex_fuel.c
 * @brief Flex Fuel Sensor Interface - GM Continental Sensor
 * 
 * Ported from Speeduino sensors.cpp/timers.cpp
 * 
 * Sensor GM Continental Flex Fuel:
 * - Frequência: 50Hz (E0) a 150Hz (E100) → % Etanol = Freq - 50
 * - Largura do pulso (HIGH): 1000µs (-40°C) a 5000µs (125°C)
 *   Temp = (41.25 * pulse_width_ms) - 81.25
 * 
 * Implementação no STM32F407:
 * - PD4 → EXTI4 (Rising + Falling edges)
 * - Interrupção mede período e largura do pulso
 * - Timer 1Hz (TIM6/TIM7) processa e filtra os valores
 */

#include "speeduino.h"
#include "globals.h"

/* ============================================================================
 * Variáveis Globais (equivalentes ao original)
 * ============================================================================ */
volatile uint16_t flexCounter = 0;          // Contador de pulsos por segundo
volatile uint32_t flexStartTime = 0;        // Início do pulso HIGH (µs)
volatile uint32_t flexPulseWidth = 0;       // Largura do pulso HIGH filtrada (µs)
volatile uint32_t flexLastRisingTime = 0;   // Tempo da última borda de subida

// Constantes do sensor GM Continental
#define FLEX_FREQ_LOW       50U     // Hz em 0% etanol
#define FLEX_FREQ_HIGH      150U    // Hz em 100% etanol
#define FLEX_PW_MIN_US      1000UL  // -40°C
#define FLEX_PW_MAX_US      5000UL  // 125°C

/* ============================================================================
 * Funções de Filtro (Low Pass Filter) - do original
 * ============================================================================ */
#define LOW_PASS_FILTER(newVal, filter, oldVal) \
    (((filter) * (newVal) + (255 - (filter)) * (oldVal)) >> 8)

/* ============================================================================
 * Handler de Interrupção EXTI4 - PD4 Flex Fuel
 * Chamado em ambas bordas (Rising + Falling)
 * ============================================================================ */
void FLEX_FUEL_EXTI_Handler(void)
{
    uint32_t nowUs = micros();
    bool pinState = digitalRead(PIN_FLEX_FUEL);

    if (pinState) {  // RISING EDGE - Início do pulso HIGH
        // Calcular largura do pulso anterior (se houver)
        if (flexStartTime > 0) {
            uint32_t pulseWidth = nowUs - flexStartTime;
            if (pulseWidth <= UINT16_MAX) {
                flexPulseWidth = LOW_PASS_FILTER((uint16_t)pulseWidth, 
                                                  configPage4.FILTER_FLEX, 
                                                  (uint16_t)flexPulseWidth);
            }
        }
        flexStartTime = nowUs;  // Marcar início do novo pulso HIGH
        
        // Calcular período (frequência) se houver borda anterior
        if (flexLastRisingTime > 0) {
            uint32_t period = nowUs - flexLastRisingTime;
            // Não fazemos nada aqui - apenas contamos pulsos por segundo
        }
        flexLastRisingTime = nowUs;
        
    } else {  // FALLING EDGE - Fim do pulso HIGH
        // A largura do pulso já foi calculada na borda de subida seguinte
        // Apenas marcamos que o pulso terminou
    }
    
    // Incrementar contador de pulsos (a cada borda de subida = 1 ciclo completo)
    if (pinState) {
        flexCounter++;
    }
}

/* ============================================================================
 * Processamento Periódico (chamado a cada 1Hz - ex: no TIM6 handler)
 * ============================================================================ */
void flexFuel_Process1Hz(void)
{
    uint16_t tempEthPct = 0;
    uint16_t currentFreq = flexCounter;
    flexCounter = 0;  // Reset para próximo segundo

    // Calcular % Etanol baseado na frequência
    if (currentFreq > FLEX_FREQ_HIGH) {
        // Erro do sensor (especificação: erro acima de 170Hz)
        tempEthPct = 0;
    } else {
        // Sensor GM Continental: 50Hz = 0%, 150Hz = 100%
        if (currentFreq >= FLEX_FREQ_LOW) {
            tempEthPct = currentFreq - FLEX_FREQ_LOW;
        } else {
            tempEthPct = 0;
        }
    }

    // Correção off-by-1
    if (tempEthPct == 1) tempEthPct = 0;

    // Filtro passa-baixa no % etanol
    currentStatus.ethanolPct = (uint8_t)LOW_PASS_FILTER(tempEthPct, 
                                                         configPage4.FILTER_FLEX, 
                                                         (uint16_t)currentStatus.ethanolPct);

    // Calcular Temperatura do Combustível pela largura do pulso
    // Fórmula original: Temp = (41.25 * PW_ms) - 81.25
    // PW em µs: 1000µs = -40°C, 5000µs = 125°C
    
    // Limitar largura do pulso
    if (flexPulseWidth < FLEX_PW_MIN_US) flexPulseWidth = FLEX_PW_MIN_US;
    if (flexPulseWidth > FLEX_PW_MAX_US) flexPulseWidth = FLEX_PW_MAX_US;

    // Cálculo otimizado (evita float): Temp_x100 = (4224 * PW_us / 1024) - 8125
    // 41.25 * 1024 ≈ 4224
    int32_t tempX100 = (int32_t)((4224UL * flexPulseWidth) >> 10) - 8125L;
    
    currentStatus.fuelTemp = (int16_t)(tempX100 / 100);  // div100
}

/* ============================================================================
 * Inicialização do Flex Fuel
 * ============================================================================ */
void flexFuel_Init(void)
{
    // Configurar PD4 como entrada com pull-up e interrupção em ambas bordas
    pinMode(PIN_FLEX_FUEL, INPUT_PULLUP);
    
    // Configurar EXTI4 para rising + falling
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    // Habilitar interrupção EXTI4
    HAL_NVIC_SetPriority(EXTI4_IRQn, 5, 0);  // Prioridade média
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    // Inicializar variáveis
    flexCounter = 0;
    flexStartTime = 0;
    flexPulseWidth = 3000;  // Valor inicial ~20°C
    flexLastRisingTime = 0;
    currentStatus.ethanolPct = 0;
    currentStatus.fuelTemp = 20;
}

/* ============================================================================
 * Wrapper para callback HAL EXTI
 * ============================================================================ */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_4) {  // PD4 - Flex Fuel
        FLEX_FUEL_EXTI_Handler();
    }
}