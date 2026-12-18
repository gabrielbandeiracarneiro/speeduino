#include "stm32f4xx_it.h"
#include "main.h"
#include "speeduino.h"
#include "flex_fuel.h"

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

void NMI_Handler(void)
{
  while (1)
  {
  }
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

void MemManage_Handler(void)
{
  while (1)
  {
  }
}

void BusFault_Handler(void)
{
  while (1)
  {
  }
}

void UsageFault_Handler(void)
{
  while (1)
  {
  }
}

void SVC_Handler(void)
{
}

void DebugMon_Handler(void)
{
}

void PendSV_Handler(void)
{
}

void SysTick_Handler(void)
{
  HAL_IncTick();
  SysTick_Speeduino_Handler();
}

void EXTI0_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_0);
}

void EXTI1_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_1);
}

void EXTI2_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_2);
}

void EXTI3_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
}

void EXTI4_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_4);
  FLEX_FUEL_EXTI_Handler();  // Processar flex fuel imediatamente
}

void EXTI9_5_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_5);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_6);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_7);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_8);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_9);
}

void EXTI15_10_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_10);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_11);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_12);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_14);
  HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_15);
}

void TIM1_CC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim1);
}

void TIM2_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim2);
}

void TIM3_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim3);
}

void TIM4_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim4);
}

void TIM5_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim5);
}

void TIM6_DAC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim6);
  Speeduino_1ms_Timer_Handler();

  // Chamar flexFuel_Process1Hz a cada 1000ms (1Hz)
  static uint16_t flex_1hz_counter = 0;
  if (++flex_1hz_counter >= 1000) {
      flex_1hz_counter = 0;
      flexFuel_Process1Hz();
  }
}

void TIM7_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim7);
}

void TIM8_CC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim8);
}

void TIM1_UP_TIM10_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim1);
  HAL_TIM_IRQHandler(&htim10);
}

void TIM1_TRG_COM_TIM11_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&htim1);
  HAL_TIM_IRQHandler(&htim11);
}

void CAN1_TX_IRQHandler(void)
{
  HAL_CAN_IRQHandler(&hcan1);
}

void CAN1_RX0_IRQHandler(void)
{
  HAL_CAN_IRQHandler(&hcan1);
}

void CAN1_RX1_IRQHandler(void)
{
  HAL_CAN_IRQHandler(&hcan1);
}

void CAN1_SCE_IRQHandler(void)
{
  HAL_CAN_IRQHandler(&hcan1);
}

void USART1_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart1);
}

void USART2_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart2);
}

void USART3_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart3);
}

void UART4_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart4);
}

void UART5_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart5);
}

void ADC_IRQHandler(void)
{
  HAL_ADC_IRQHandler(&hadc1);
  HAL_ADC_IRQHandler(&hadc2);
  HAL_ADC_IRQHandler(&hadc3);
}

void SPI1_IRQHandler(void)
{
  HAL_SPI_IRQHandler(&hspi1);
}

void SPI2_IRQHandler(void)
{
  HAL_SPI_IRQHandler(&hspi2);
}

void SPI3_IRQHandler(void)
{
  HAL_SPI_IRQHandler(&hspi3);
}

void I2C1_EV_IRQHandler(void)
{
  HAL_I2C_EV_IRQHandler(&hi2c1);
}

void I2C1_ER_IRQHandler(void)
{
  HAL_I2C_ER_IRQHandler(&hi2c1);
}

void I2C2_EV_IRQHandler(void)
{
  HAL_I2C_EV_IRQHandler(&hi2c2);
}

void I2C2_ER_IRQHandler(void)
{
  HAL_I2C_ER_IRQHandler(&hi2c2);
}

void RTC_WKUP_IRQHandler(void)
{
  HAL_RTCEx_WakeUpTimerIRQHandler(&hrtc);
}

void DMA1_Stream0_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim1.hdma[TIM_DMA_ID_CC1]);
}

void DMA1_Stream1_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim1.hdma[TIM_DMA_ID_CC2]);
}

void DMA1_Stream2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim1.hdma[TIM_DMA_ID_CC3]);
}

void DMA1_Stream3_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim1.hdma[TIM_DMA_ID_CC4]);
}

void DMA1_Stream4_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim2.hdma[TIM_DMA_ID_CC1]);
}

void DMA1_Stream5_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim2.hdma[TIM_DMA_ID_CC2]);
}

void DMA1_Stream6_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim2.hdma[TIM_DMA_ID_CC3]);
}

void DMA1_Stream7_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim2.hdma[TIM_DMA_ID_CC4]);
}

void DMA2_Stream0_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim3.hdma[TIM_DMA_ID_CC1]);
}

void DMA2_Stream1_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim3.hdma[TIM_DMA_ID_CC2]);
}

void DMA2_Stream2_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim3.hdma[TIM_DMA_ID_CC3]);
}

void DMA2_Stream3_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim3.hdma[TIM_DMA_ID_CC4]);
}

void DMA2_Stream4_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim4.hdma[TIM_DMA_ID_CC1]);
}

void DMA2_Stream5_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim4.hdma[TIM_DMA_ID_CC2]);
}

void DMA2_Stream6_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim4.hdma[TIM_DMA_ID_CC3]);
}

void DMA2_Stream7_IRQHandler(void)
{
  HAL_DMA_IRQHandler(htim4.hdma[TIM_DMA_ID_CC4]);
}