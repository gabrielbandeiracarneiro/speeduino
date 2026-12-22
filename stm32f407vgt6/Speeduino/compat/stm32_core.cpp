/**
 * Arduino.cpp - Implementacao do shim Arduino -> CMSIS/STM32F407.
 *
 * Tempo: micros() = TIM2->CNT (contador livre de 32 bits, 1 us/tick).
 * GPIO: mapeamento (porta<<4)|pin; saidas atomicas via BSRR quando no
 * caminho critico (a camada Board/ e usada diretamente por scheduledIO).
 * attachInterrupt: registra a ISR do Speeduino e configura a borda EXTI;
 * os hooks board_on_* (definidos fracos em Board/board_irq.cpp) sao
 * sobrescritos aqui para despachar a ISR registrada.
 */
#include "stm32_core.h"
#include "board_exti.h"
#include "board_hooks.h"
#include "board_pins.h"
#include "usart.h"   // huart1 (handle HAL do USART1)

/* ------------------------------------------------------------------ */
/* Tabela de portas                                                     */
/* ------------------------------------------------------------------ */
static GPIO_TypeDef* const g_ports[8] = {
  GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF, GPIOG, GPIOH
};

GPIO_TypeDef* digitalPinToPort(uint32_t pin) {
  const uint32_t idx = (pin >> 4) & 0x7;
  return (pin == NOT_A_PIN) ? nullptr : g_ports[idx];
}

uint32_t digitalPinToBitMask(uint32_t pin) {
  return 1u << (pin & 0xF);
}

volatile uint32_t* portOutputRegister(GPIO_TypeDef* port) {
  return port ? &port->ODR : nullptr;
}

volatile uint32_t* portInputRegister(GPIO_TypeDef* port) {
  return port ? &port->IDR : nullptr;
}

/* ------------------------------------------------------------------ */
/* Tempo                                                                */
/* ------------------------------------------------------------------ */
unsigned long micros(void) {
  return TIM2->CNT;   // contador livre 1 us (32 bits, wrap ~71,6 min)
}

unsigned long millis(void) {
  // Limitacao conhecida: herda o wrap de micros() (~71,6 min). Suficiente
  // para a Fase 1 (timing de loop/comms); um contador de 1 ms dedicado e
  // incremento futuro. O agendamento do motor usa micros(), que e exato.
  return (unsigned long)(micros() / 1000UL);
}

// micros_safe() e macro no board header (alias de micros()); sem funcao aqui.

void delay(unsigned long ms) {
  const unsigned long start = micros();
  const unsigned long target = ms * 1000UL;
  while ((unsigned long)(micros() - start) < target) { /* busy-wait */ }
}

void delayMicroseconds(unsigned int us) {
  const unsigned long start = micros();
  while ((unsigned long)(micros() - start) < (unsigned long)us) { /* busy-wait */ }
}

/* ------------------------------------------------------------------ */
/* GPIO                                                                 */
/* ------------------------------------------------------------------ */
void pinMode(uint32_t pin, uint32_t mode) {
  GPIO_TypeDef* port = digitalPinToPort(pin);
  if (!port) return;
  const uint32_t bit = 1u << (pin & 0xF);
  const uint32_t sh = (pin & 0xF) * 2;   // MODER/PUPDR: 2 bits por pino

  // Atualiza MODER/PUPDR/OTYPER de forma atomica (evita corrida com ISR
  // que eventualmente altere outro pino da mesma porta).
  const uint32_t primask = __get_PRIMASK();
  __disable_irq();
  uint32_t moder = port->MODER;
  uint32_t pupd = port->PUPDR;
  uint32_t otyper = port->OTYPER;
  moder &= ~(3u << sh);
  pupd &= ~(3u << sh);
  if (mode == OUTPUT || mode == OUTPUT_OPENDRAIN) {
    moder |= (1u << sh);                 // 01 = output
    if (mode == OUTPUT_OPENDRAIN) { otyper |= bit; }
    else { otyper &= ~bit; }             // push-pull
  } else if (mode == INPUT_ANALOG) {
    moder |= (3u << sh);                 // 11 = analog
  } else {
    // 00 = input; PUPDR: 00 sem pull, 01 pull-up, 10 pull-down
    if (mode == INPUT_PULLUP) { pupd |= (1u << sh); }
    else if (mode == INPUT_PULLDOWN) { pupd |= (2u << sh); }
  }
  port->MODER = moder;
  port->PUPDR = pupd;
  port->OTYPER = otyper;
  __set_PRIMASK(primask);
}

void digitalWrite(uint32_t pin, uint32_t val) {
  GPIO_TypeDef* port = digitalPinToPort(pin);
  if (!port) return;
  const uint32_t bm = digitalPinToBitMask(pin);
  // Escrita atomica via BSRR: set (bit baixo) ou reset (bit alto).
  port->BSRR = val ? bm : (bm << 16);
}

int digitalRead(uint32_t pin) {
  GPIO_TypeDef* port = digitalPinToPort(pin);
  if (!port) return 0;
  return (port->IDR & digitalPinToBitMask(pin)) ? HIGH : LOW;
}

uint32_t pinIsReserved(uint32_t pin) {
  // Pinos fixos de perifericos/placa: nao podem ser reatribuidos pela tune
  // (aux inputs, pinos selecionaveis etc).
  // NAO entram aqui:
  //  - entradas ADC (PA0/PA4/PB1/PC0..PC5): expostas a tune (A0..A8)
  //    para sensores opcionais/aux analogicos;
  //  - PD4 (flex): init.cpp usa !pinIsReserved(pinFlex) para attachInterrupt;
  //  - PA8 (VSS) fica reservado e init.cpp trata PA8 explicitamente.
  switch (pin) {
    // UART1, USB OTG FS, SWD
    case PA9: case PA10: case PA11: case PA12: case PA13: case PA14:
    // CS flash (PA15), SPI1 (PB3/4/5), osc 32k (PC14/15), CAN1 (PD0/1)
    case PA15: case PB3: case PB4: case PB5: case PC14: case PC15:
    case PD0: case PD1:
    // Triggers, VSS (PA8), A/C request, LED (PA1), saidas fixas, reles,
    // tach, pinos dummy (PA3)
    // PE0: liberado (crank movido para PA6/TIM3_CH1)
    case PE1: case PA2: case PA3: case PA8: case PA1:
    // PA6: crank input capture (TIM3_CH1)
    case PA6:
    case PD12: case PD13: case PD14: case PD15:
    case PD7: case PB9: case PE2: case PE5: case PE7:
    case PE3: case PE6: case PC6: case PC7: case PD3: case PE9: case PC13:
      return 1;
    default:
      return 0;
  }
}

/* ------------------------------------------------------------------ */
/* ADC: ADC1 + DMA2 Stream0 (CubeMX: scan continuo 9 canais, 12 bits)   */
/*                                                                      */
/* Ordem dos ranks (Core/Src/adc.c) = A0..A8:                           */
/*   0:PA0(IN0)  1:PA4(IN4)  2:PB1(IN9)  3:PC0(IN10) 4:PC1(IN11)        */
/*   5:PC2(IN12) 6:PC3(IN13) 7:PC4(IN14) 8:PC5(IN15)                    */
/* O DMA roda em modo circular direto para RAM, sem interrupcao: o      */
/* analogRead() so le o buffer (custo de RAM, sem HAL no caminho).      */
/* ------------------------------------------------------------------ */
#define BOARD_ADC_CHANNELS 9

static volatile uint16_t g_adcDmaBuf[BOARD_ADC_CHANNELS];
static bool g_adcStarted = false;
static uint8_t g_adcBits = 10;   // Speeduino espera 10 bits (0..1023)

static const uint32_t g_adcPins[BOARD_ADC_CHANNELS] = {
  PA0, PA4, PB1, PC0, PC1, PC2, PC3, PC4, PC5
};

void board_adc_start(void) {
  if (g_adcStarted) return;

  // Desabilita o stream antes de reprogramar (necessario em circular).
  DMA2_Stream0->CR &= ~DMA_SxCR_EN;
  uint32_t timeout = 100000u;
  while ((DMA2_Stream0->CR & DMA_SxCR_EN) && (--timeout != 0u)) { }

  // Limpa todos os flags do Stream0 (LIFCR bits 0..5).
  DMA2->LIFCR = DMA_LIFCR_CFEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CTEIF0 |
                DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTCIF0;

  // Canal 0 (ADC1), periferico->memoria, halfword, MINC, circular, sem IRQ.
  DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
  DMA2_Stream0->M0AR = (uint32_t)&g_adcDmaBuf[0];
  DMA2_Stream0->NDTR = BOARD_ADC_CHANNELS;
  DMA2_Stream0->FCR  = 0u;
  DMA2_Stream0->CR   = DMA_SxCR_MINC | DMA_SxCR_CIRC |
                       DMA_SxCR_PSIZE_0 | DMA_SxCR_MSIZE_0;
  DMA2_Stream0->CR  |= DMA_SxCR_EN;

  // ADC1 ja configurado por MX_ADC1_Init(): scan, continuo, 12 bits.
  ADC1->SR = 0u;
  ADC1->CR2 |= ADC_CR2_DMA | ADC_CR2_DDS;
  ADC1->CR2 |= ADC_CR2_ADON;
  ADC1->CR2 |= ADC_CR2_SWSTART;
  g_adcStarted = true;
}

int analogRead(uint32_t pin) {
  for (uint8_t i = 0; i < BOARD_ADC_CHANNELS; ++i) {
    if (pin == g_adcPins[i]) {
      const uint16_t raw = g_adcDmaBuf[i];
      if (g_adcBits >= 12u) return (int)raw;
      if (g_adcBits == 0u) return 0;
      return (int)(raw >> (12u - g_adcBits));
    }
  }
  return 0;   // pino fora de A0..A8
}

void analogWrite(uint32_t pin, int val) {
  (void)pin; (void)val; // TODO: PWM (fan/boost) - hardware atual e on/off
}

void analogWriteResolution(int bits) { (void)bits; }
int  analogReadResolution(int bits) {
  if (bits >= 1 && bits <= 12) { g_adcBits = (uint8_t)bits; }
  return (int)g_adcBits;
}

/* ------------------------------------------------------------------ */
/* attachInterrupt: registro de ISR + borda EXTI                        */
/*                                                                      */
/* Linhas EXTI usadas: PE1=cam(1), PD4=flex(4).                         */
/* CRANK agora usa TIM3_CH1 Input Capture (PA6) em vez de EXTI0.        */
/* VSS usa TIM1_CH1 Input Capture (PA8).                                */
/*                                                                      */
/* Os hooks board_on_* (definidos fracos em Board/board_irq.cpp) sao    */
/* sobrescritos aqui para despachar a ISR registrada.                   */
/* ------------------------------------------------------------------ */
static void (*volatile g_camIsr)(void)   = nullptr;
static void (*volatile g_flexIsr)(void)  = nullptr;
static void (*volatile g_vssIsr)(void)   = nullptr;

void attachInterrupt(uint32_t pin, void (*userFunc)(void), int mode) {
  const GPIO_TypeDef* port = digitalPinToPort(pin);
  const uint32_t pinNo = pin & 0xF;
  const bool rising  = (mode == RISING) || (mode == CHANGE);
  const bool falling = (mode == FALLING) || (mode == CHANGE);

  if (port == GPIOE && pinNo == BOARD_PIN_CAM) {
    g_camIsr = userFunc;
    board_exti_set_edge(BOARD_EXTI_LINE_CAM, rising, falling);
  } else if (port == GPIOD && pinNo == BOARD_PIN_FLEX) {
    g_flexIsr = userFunc;
    board_exti_set_edge(BOARD_EXTI_LINE_FLEX, rising, falling);
  } else if (port == GPIOA && pinNo == BOARD_PIN_VSS) {
    // VSS = PA8 = TIM1_CH1 em captura de entrada (CubeMX: PSC=167 -> 1 us).
    g_vssIsr = userFunc;
    TIM1->SR = ~TIM_SR_CC1IF;
    TIM1->CCER |= TIM_CCER_CC1E;
    TIM1->DIER |= TIM_DIER_CC1IE;
    TIM1->CR1 |= TIM_CR1_CEN;
  }
  // CRANK (PE0) nao usa mais EXTI: foi movido para TIM3_CH1 Input Capture (PA6).
  // Nao facemos nada aqui para PE0/EXTI0.
}

void detachInterrupt(uint32_t pin) {
  const GPIO_TypeDef* port = digitalPinToPort(pin);
  const uint32_t pinNo = pin & 0xF;
  if (port == GPIOE && pinNo == BOARD_PIN_CAM) { g_camIsr = nullptr; }
  else if (port == GPIOD && pinNo == BOARD_PIN_FLEX) { g_flexIsr = nullptr; }
  else if (port == GPIOA && pinNo == BOARD_PIN_VSS) {
    g_vssIsr = nullptr;
    TIM1->DIER &= ~TIM_DIER_CC1IE;
  }
  // CRANK nao usa EXTI; nada a fazer para PE0.
}

/* ------------------------------------------------------------------ */
/* Glue: sobrescreve os hooks fracos de Board/board_irq.cpp para        */
/* despachar as ISR registradas via attachInterrupt.                    */
/* ------------------------------------------------------------------ */
/* CRANK e tratado diretamente em TIM3_IRQHandler (Input Capture)       */
/* e chama board_on_crank(ts) com timestamp do CCR1.                   */
extern "C" {
void board_on_cam(uint32_t ts)   { (void)ts; if (g_camIsr)   g_camIsr(); }
void board_on_flex(uint32_t ts)  { (void)ts; if (g_flexIsr)  g_flexIsr(); }
void board_on_vss(uint32_t ts)   { (void)ts; if (g_vssIsr)   g_vssIsr(); }
}

/* ------------------------------------------------------------------ */
/* Instancias dos stubs                                                 */
/* ------------------------------------------------------------------ */
/* --- SerialUART: USART1 via HAL UART (porta primaria TunerStudio) ---
 * RX: HAL_UART_Receive_IT (1 byte) + HAL_UART_RxCpltCallback -> ring buffer
 *     lock-free (SPSC: rxHead so o ISR, rxTail so o main).
 * TX: HAL_UART_Transmit bloqueante.
 * USART1 ja configurado pelo MX_USART1_UART_Init (115200 8N1, PA9/PA10).
 */
SerialUART::SerialUART() : rxHead(0), rxTail(0), rxByte(0) {}

void SerialUART::begin(unsigned long baud) {
  (void)baud;   // USART1 ja esta em 115200 (MX_USART1_UART_Init)
  rxHead = rxTail = 0;
  HAL_UART_Receive_IT(&huart1, &rxByte, 1);   // inicia RX por interrupcao
}

int SerialUART::available(void) {
  return (int)((rxHead - rxTail + RXBUF) % RXBUF);
}

int SerialUART::peek(void) {
  return (rxHead != rxTail) ? (int)rxRing[rxTail] : -1;
}

int SerialUART::read(void) {
  if (rxHead == rxTail) return -1;
  const uint8_t b = rxRing[rxTail];
  rxTail = (uint16_t)((rxTail + 1) % RXBUF);
  return (int)b;
}

size_t SerialUART::write(uint8_t b) {
  HAL_UART_Transmit(&huart1, &b, 1, 100);
  return 1;
}

size_t SerialUART::write(const uint8_t* buf, size_t n) {
  if (n == 0) return 0;
  HAL_UART_Transmit(&huart1, (uint8_t*)buf, (uint16_t)n, (uint32_t)n * 2 + 100);
  return n;
}

size_t SerialUART::availableForWrite(void) { return 255; }  // TX bloqueante: sempre ha espaco
void SerialUART::flush(void) { /* TX e bloqueante; nada pendente */ }

void SerialUART::irqRx(void) {
  const uint16_t next = (uint16_t)((rxHead + 1) % RXBUF);
  if (next != rxTail) {                 // cheio? descarta o byte (overrun)
    rxRing[rxHead] = rxByte;
    rxHead = next;
  }
  HAL_UART_Receive_IT(&huart1, &rxByte, 1);   // re-arma para o proximo byte
}

// Callback de RX completo do HAL UART (sobrescreve a versao fraca do HAL).
extern "C" void HAL_UART_RxCpltCallback(UART_HandleTypeDef* huart) {
  if (huart->Instance == USART1) {
    Serial.irqRx();
  }
}

SerialUART Serial;
SerialShim Serial1;
SerialShim Serial2;
SerialShim Serial3;

/* --- SPIClass: SPI1 bare-metal (flash W25Q16 / EEPROM emulation) ---
 * O SPI1 e configurado pelo CubeMX (MX_SPI1_Init): master, 8-bit, mode 0,
 * NSS software, prescaler /4 => 21 MHz no APB2 (84 MHz). A lib pede
 * 22,5 MHz; 21 MHz e o mais proximo atingivel com prescaler inteiro e
 * esta dentro da spec do W25Q16.
 */
void SPIClass::begin(void) {
  // Nada a fazer: MX_SPI1_Init() ja habilitou SPI1 + GPIO PB3/PB4/PB5.
}

void SPIClass::end(void) {
  SPI1->CR1 &= ~SPI_CR1_SPE;
}

void SPIClass::beginTransaction(const SPISettings& s) {
  (void)s; // config fixa: mode 0, MSB, prescaler /4 (21 MHz)
  // MSTR + SSM/SSI (NSS software, evita mode fault) + BR /4 + SPE.
  SPI1->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_0 | SPI_CR1_SPE;
}

void SPIClass::endTransaction(void) {
  // CS e GPIO manual (PA15); nada a fazer.
}

uint8_t SPIClass::transfer(uint8_t d) {
  // Limites de timeout evitam travar caso o SPI1 esteja mal configurado.
  uint32_t timeout = 1u << 20;
  while ((SPI1->SR & SPI_SR_TXE) == 0) { if (--timeout == 0) break; }
  SPI1->DR = d;
  timeout = 1u << 20;
  while ((SPI1->SR & SPI_SR_RXNE) == 0) { if (--timeout == 0) break; }
  return (uint8_t)(SPI1->DR & 0xFF);
}

uint16_t SPIClass::transfer16(uint16_t d) {
  return (uint16_t)(((uint16_t)transfer((uint8_t)(d >> 8)) << 8) |
                    (uint16_t)transfer((uint8_t)(d & 0xFF)));
}

uint32_t SPIClass::transfer32(uint32_t d) {
  uint32_t r = 0;
  for (uint8_t i = 0; i < 4; i++) {
    r = (r << 8) | (uint32_t)transfer((uint8_t)(d >> (24 - 8 * i)));
  }
  return r;
}

SPIClass SPI;
// O objeto EEPROM (SPI_EEPROM_Class) vive em board_f407_speeduino.cpp.

/* ------------------------------------------------------------------ */
/* Utilidades                                                           */
/* ------------------------------------------------------------------ */
uint16_t freeRam(void) {
  // Estimativa: espaco entre o topo da heap e a pilha. A ld do CubeIDE
  // exporta _estack; sem simbolos de heap dedicados, retorna 0 (debug).
  return 0;
}

unsigned long pulseIn(uint32_t pin, uint32_t state, unsigned long timeout) {
  (void)pin; (void)state; (void)timeout;
  return 0;
}

void shiftOut(uint32_t dataPin, uint32_t clockPin, uint8_t bitOrder, uint8_t val) {
  (void)dataPin; (void)clockPin; (void)bitOrder; (void)val;
}

void tone(uint32_t pin, unsigned int frequency, unsigned long duration) {
  (void)pin; (void)frequency; (void)duration;
}

void noTone(uint32_t pin) { (void)pin; }

void _init(void) { /* nada a fazer: MX_*_Init() ja configurou o hardware */ }
