/**
 * Arduino.h - Shim de compatibilidade Arduino -> CMSIS/STM32F407.
 *
 * Fornece a surface da API Arduino que o Speeduino consome, implementada
 * sobre CMSIS puro (sem HAL) e a camada Board/. Cobre a Fase 1 (nucleo do
 * motor): tempo, interrupcoes, GPIO, PROGMEM/F(), math e stubs de
 * Serial/SPI/EEPROM/String para os arquivos compilarem.
 *
 * Regras de baixo nivel (herdadas da camada Board/): saidas somente via
 * BSRR, sem HAL em caminho critico.
 */
#ifndef STM32_CORE_H_SHIM
#define STM32_CORE_H_SHIM

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stm32f4xx.h"

/* ------------------------------------------------------------------ */
/* Tipos Arduino                                                        */
/* ------------------------------------------------------------------ */
typedef uint8_t  byte;
typedef bool     boolean;   // alias legado do Arduino ('bool' ja e keyword C++)
typedef uint16_t word;      // Arduino 'word' (16 bits)
#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

// Contagens de pinos da placa (usadas por globals.h p/ BOARD_MAX_*).
#define NUM_DIGITAL_PINS   64
#define NUM_ANALOG_INPUTS  16
#define NOT_A_PIN          0xFFFFFFFF
#define NOT_A_PORT         0
#define INPUT              0x0
#define OUTPUT             0x1
#define INPUT_PULLUP       0x2
#define INPUT_PULLDOWN     0x3
#define OUTPUT_OPENDRAIN   0x4
#define INPUT_ANALOG       0x5
#define HIGH               0x1
#define LOW                0x0
#define LED_BUILTIN        1   // PA1: LED da placa (indicador de funcionamento)

// Modos de gatilho EXTI (attachInterrupt)
#define LOW_change    1
#define RISING        2
#define FALLING       3
#define CHANGE        4

/* ------------------------------------------------------------------ */
/* Tempo (base: TIM2 contador livre 1 us)                              */
/* ------------------------------------------------------------------ */
unsigned long micros(void);
unsigned long millis(void);
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
// micros_safe() e definido como macro no board header (alias de micros()).

/* ------------------------------------------------------------------ */
/* Interrupcoes globais (PRIMASK)                                      */
/* ------------------------------------------------------------------ */
#define noInterrupts() (__disable_irq())
#define interrupts()   (__enable_irq())

/* ------------------------------------------------------------------ */
/* Interrupts externas (EXTI)                                          */
/* ------------------------------------------------------------------ */
void    attachInterrupt(uint32_t pin, void (*userFunc)(void), int mode);
void    detachInterrupt(uint32_t pin);
#define digitalPinToInterrupt(p) ((p))

/* ------------------------------------------------------------------ */
/* GPIO digital                                                         */
/*                                                                      */
/* Convencao de pino Arduino desta porta: (indicePorta << 4) | pinNo.   */
/* indicePorta: A=0 B=1 C=2 D=3 E=4 F=5 G=6 H=7. Ex.: PD12 = (3<<4)|12  */
/* = 60. Portas STM32F4 GPIO: MODER 0x00, IDR 0x10, ODR 0x14, BSRR 0x18.*/
/* ------------------------------------------------------------------ */
#define ARD_PORT_A 0
#define ARD_PORT_B 1
#define ARD_PORT_C 2
#define ARD_PORT_D 3
#define ARD_PORT_E 4
#define ARD_PORT_F 5
#define ARD_PORT_G 6
#define ARD_PORT_H 7
#define ARD_PIN(portIdx, pinNo) (((portIdx) << 4) | ((pinNo) & 0xF))

// Nomes de pino STM32 (PA0..PH15) sobre o esquema ARD_PIN.
#include "stm32_pins.h"

void     pinMode(uint32_t pin, uint32_t mode);
void     digitalWrite(uint32_t pin, uint32_t val);
int      digitalRead(uint32_t pin);
uint32_t digitalPinToBitMask(uint32_t pin);
GPIO_TypeDef* digitalPinToPort(uint32_t pin);          // porta ou 0
volatile uint32_t* portOutputRegister(GPIO_TypeDef* port); // &port->ODR
volatile uint32_t* portInputRegister(GPIO_TypeDef* port);  // &port->IDR

uint32_t pinIsReserved(uint32_t pin);

/* ------------------------------------------------------------------ */
/* ADC / PWM (sensors: Fase 1 usa analogRead)                          */
/* ------------------------------------------------------------------ */
int  analogRead(uint32_t pin);
void analogWrite(uint32_t pin, int val);
void analogWriteResolution(int bits);
int  analogReadResolution(int bits);
/* Liga o ADC1 + DMA2 Stream0 (scan continuo, 9 canais A0..A8).
 * Chamada uma vez em initBoard(); analogRead() apenas le o buffer em RAM. */
void board_adc_start(void);

/* ------------------------------------------------------------------ */
/* Math / bits (macros no estilo Arduino)                              */
/* ------------------------------------------------------------------ */
#ifndef min
#define min(a,b) ((a)<(b)?(a):(b))
#endif
#ifndef max
#define max(a,b) ((a)>(b)?(a):(b))
#endif
#define constrain(amt,low,high) ((amt)<(low)?(low):((amt)>(high)?(high):(amt)))
#define map(x,in_min,in_max,out_min,out_max) \
    (((x) - (in_min)) * (long)(out_max - out_min) / ((long)(in_max) - (in_min)) + (out_min))
#define bitRead(value, bit) (((value) >> (bit)) & 0x01)
#define bitSet(value, bit)   ((value) |= (1UL << (bit)))
#define bitClear(value, bit) ((value) &= ~(1UL << (bit)))
#define bitWrite(value, bit, bitvalue) ((bitvalue) ? bitSet(value, bit) : bitClear(value, bit))
#define bit(b) (1UL << (b))
#ifndef round
#define round(x) ((x)>=0 ? (long)((x)+0.5) : (long)((x)-0.5))
#endif
#define radians(x) ((x) * 0.017453292519943295)
#define degToRad(x) radians(x)
#define radToDeg(x) ((x) * 57.29577951308232)
#define sq(x) ((x)*(x))
#ifndef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif
#define lowByte(w) ((uint8_t)((w) & 0xff))
#define highByte(w) ((uint8_t)((w) >> 8))
#define word(h,l) ((uint16_t)(((h) << 8) | (l)))
#define bitIsset(var,pos) BIT_CHECK(var,pos)

/* ------------------------------------------------------------------ */
/* PROGMEM / flash (em ARM const ja fica em flash)                     */
/* ------------------------------------------------------------------ */
#ifndef PROGMEM
#define PROGMEM
#endif
#define PGM_P     const char *
#define PGM_VOID_P void *
#define PSTR(s)   (s)
#define F(x)      (x)
#define STRIBUF  128

#define pgm_read_byte(addr)     (*(const volatile uint8_t  *)(addr))
#define pgm_read_word(addr)     (*(const volatile uint16_t *)(addr))
#define pgm_read_short(addr)    pgm_read_word(addr)
#define pgm_read_dword(addr)    (*(const volatile uint32_t *)(addr))
#define pgm_read_long(addr)     pgm_read_dword(addr)
#define pgm_read_float(addr)    (*(const volatile float    *)(addr))
#define pgm_read_ptr(addr)      (*(void * const volatile   *)(addr))
#define pgm_read_byte_near(addr)   pgm_read_byte(addr)
#define pgm_read_word_near(addr)   pgm_read_word(addr)
#define pgm_read_dword_near(addr)  pgm_read_dword(addr)

#define strcpy_P      strcpy
#define strncpy_P     strncpy
#define strcat_P      strcat
#define strncat_P     strncat
#define strcmp_P      strcmp
#define strncmp_P     strncmp
#define strlen_P      strlen
#define strcasecmp_P  strcasecmp
#define memcpy_P      memcpy
#define memmem_P      memchr
#define sprintf_P     sprintf
#define vsnprintf_P   vsnprintf
#define snprintf_P    snprintf
#define strstr_P      strstr
#define strchr_P      strchr
#define strrchr_P     strrchr

/* ------------------------------------------------------------------ */
/* Utilidades                                                          */
/* ------------------------------------------------------------------ */
uint16_t freeRam(void);
void     _init(void);
unsigned long pulseIn(uint32_t pin, uint32_t state, unsigned long timeout);
void     shiftOut(uint32_t dataPin, uint32_t clockPin, uint8_t bitOrder, uint8_t val);
void     tone(uint32_t pin, unsigned int frequency, unsigned long duration);
void     noTone(uint32_t pin);

/* ------------------------------------------------------------------ */
/* Stub Serial (Fase 1: no-op; Fase 2 liga na USART1)                  */
/* ------------------------------------------------------------------ */
// Classe base das portas seriais (comms.h usa Stream *pPrimarySerial).
// Stub Fase 1: no-op. A Fase 2 liga na USART1 real.
class Stream {
public:
  // Virtuais: o stream UART/CDC real sobrescreve via Stream* (pPrimarySerial).
  virtual void begin(unsigned long baud) { (void)baud; }
  virtual void end(void) {}
  virtual int  available(void) { return 0; }
  virtual int  peek(void) { return -1; }
  virtual int  read(void) { return -1; }
  virtual size_t write(uint8_t b) { (void)b; return 1; }
  virtual size_t write(const uint8_t *buf, size_t n) { (void)buf; return n; }
  virtual size_t write(const char* s) { return s ? write((const uint8_t*)s, strlen(s)) : 0; }
  virtual size_t availableForWrite(void) { return 0; }
  virtual void flush(void) {}
  void print(const char *s) { (void)s; }
  void print(char c) { (void)c; }
  void print(int n, int base = 10) { (void)n; (void)base; }
  void print(unsigned int n, int base = 10) { (void)n; (void)base; }
  void print(long n, int base = 10) { (void)n; (void)base; }
  void print(unsigned long n, int base = 10) { (void)n; (void)base; }
  void print(double n, int digits = 2) { (void)n; (void)digits; }
  void println(void) {}
  void println(const char *s) { (void)s; }
  void println(char c) { (void)c; }
  void println(int n, int base = 10) { (void)n; (void)base; }
  void println(unsigned int n, int base = 10) { (void)n; (void)base; }
  void println(long n, int base = 10) { (void)n; (void)base; }
  void println(unsigned long n, int base = 10) { (void)n; (void)base; }
  void println(double n, int digits = 2) { (void)n; (void)digits; }
  operator bool() const { return true; }
};
class SerialShim : public Stream {};

// Stream serial baseado em USART1 (HAL UART) - porta primaria do TunerStudio
// (PA9 TX / PA10 RX). RX guiado por interrupcao (HAL_UART_Receive_IT +
// HAL_UART_RxCpltCallback) num ring buffer lock-free (SPSC: head=ISR,
// tail=main). TX bloqueante (HAL_UART_Transmit): robusto para request/response;
// rajadas grandes (tooth log) pausam o loop() momentaneamente.
// init.cpp o escolhe como pPrimarySerial (= &Serial).
class SerialUART : public Stream {
public:
  SerialUART();
  virtual void     begin(unsigned long baud) override;
  virtual int      available(void) override;
  virtual int      peek(void) override;
  virtual int      read(void) override;
  virtual size_t   write(uint8_t b) override;
  virtual size_t   write(const uint8_t* buf, size_t n) override;
  virtual size_t   availableForWrite(void) override;
  virtual void     flush(void) override;
  void irqRx(void);   // chamado por HAL_UART_RxCpltCallback (Arduino.cpp)
private:
  enum { RXBUF = 512 };          // potencia de 2
  uint8_t           rxRing[RXBUF];
  volatile uint16_t rxHead;      // escrito so pelo ISR (irqRx)
  volatile uint16_t rxTail;      // escrito so pelo main (read)
  uint8_t           rxByte;      // alvo do HAL_UART_Receive_IT
};
extern SerialUART Serial;
extern SerialShim Serial1;
extern SerialShim Serial2;
extern SerialShim Serial3;

/* ------------------------------------------------------------------ */
/* Stub SPI / EEPROM (Fase 2/3)                                        */
/* ------------------------------------------------------------------ */
// Constantes de pino SPI desta porta (SPI1: PB3=SCK, PB4=MISO, PB5=MOSI).
// Usadas por init.cpp (bloco MC33810, inativo) e pela flash W25Q16 (Fase 2).
#define SCK  ARD_PIN(ARD_PORT_B, 3)
#define MISO ARD_PIN(ARD_PORT_B, 4)
#define MOSI ARD_PIN(ARD_PORT_B, 5)

// Constantes de modo SPI / ordem de bits e SPISettings (usados por
// acc_mc33810.h; o MC33810 nao e usado nesta porta, mas precisa compilar).
#define MSBFIRST 1
#define LSBFIRST 0
#define SPI_MODE0 0
#define SPI_MODE1 1
#define SPI_MODE2 2
#define SPI_MODE3 3
#define SPI_CLOCK_DIV2 2
#define SPI_CONTINUE 0
#define SPI_LAST 1
class SPISettings {
public:
  SPISettings(uint32_t clock = 4000000, uint8_t order = MSBFIRST, uint8_t mode = SPI_MODE0)
    : _clock(clock), _order(order), _mode(mode) {}
  uint32_t _clock;
  uint8_t  _order;
  uint8_t  _mode;
};
// Driver SPI1 real (bare-metal: SPI1->CR1/SR/DR). Pinos fixos pelo CubeMX
// (PB3=SCK, PB4=MISO, PB5=MOSI via MX_SPI1_Init); CS e GPIO manual
// (flash W25Q16: PA15, comutado via digitalWrite pela lib SPIAsEEPROM).
// Stateless => copiavel trivialmente (Flash_SPI_Config guarda SPIClass
// por valor). Usado pela emulacao de EEPROM (SPIAsEEPROM/winbondflash)
// e pelo acc_mc33810 (inativo nesta porta).
class SPIClass {
public:
  SPIClass(uint32_t sck = 0, uint32_t miso = 0, uint32_t mosi = 0) {
    (void)sck; (void)miso; (void)mosi; // SPI1 fixo; pinos ignorados
  }
  void begin(void);
  void end(void);
  void beginTransaction(const SPISettings& s = SPISettings());
  void endTransaction(void);
  uint8_t  transfer(uint8_t d);
  uint16_t transfer16(uint16_t d);
  uint32_t transfer32(uint32_t d);
  void usingInterrupt(int n) { (void)n; }
  void setBitOrder(uint8_t o) { (void)o; }
  void setDataMode(uint8_t m) { (void)m; }
  void setClockDivider(uint8_t d) { (void)d; }
  void setBitRate(uint32_t r) { (void)r; }
  void setFrequency(uint32_t f) { (void)f; }
  void setBitSampling(uint8_t s) { (void)s; }
};
extern SPIClass SPI;

// Chip-select padrao do Arduino: nesta porta o CS da flash e PA15.
#define SS ARD_PIN(ARD_PORT_A, 15)

// O objeto EEPROM (read/write/update/get/put/length) e fornecido pelo board
// header (board_f407_speeduino.h): SPI_EEPROM_Class na flash W25Q16 via
// SPI1. Nao ha stub global aqui (evita colisao de simbolo).

/* ------------------------------------------------------------------ */
/* String minima (uso restrito; comms completo e Fase 2)               */
/* ------------------------------------------------------------------ */
class String {
public:
  String() {}
  // Implementacao completa nao necessaria na Fase 1.
  unsigned int length() const { return 0; }
  bool isEmpty() const { return true; }
  char charAt(unsigned int i) const { (void)i; return 0; }
  const char* c_str() const { return ""; }
  operator const char*() const { return ""; }
};

#endif // STM32_CORE_H_SHIM
