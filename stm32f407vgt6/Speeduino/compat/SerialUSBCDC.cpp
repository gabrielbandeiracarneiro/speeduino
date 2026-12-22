/**
 * SerialUSBCDC.cpp - Implementacao do stream USB CDC (ver SerialUSBCDC.h).
 * Usa a stack USB CDC gerada pelo CubeMX (usbd_cdc_if: CDC_Transmit_FS e
 * hUsbDeviceFS). TX bloqueante com timeout; RX via ring buffer SPSC.
 */
#include "stm32_core.h"
#include "SerialUSBCDC.h"
#include "usbd_cdc_if.h"   // CDC_Transmit_FS, USBD_CDC_HandleTypeDef, USBD_OK/BUSY

extern USBD_HandleTypeDef hUsbDeviceFS;   // definido em usb_device.c (CubeMX)

// Leitura volátil de TxState (o ISR do USB zera ao completar). Retorna 0 se a
// USB ainda nao esta pronta (pClassData nulo) - tratado como ocioso.
static inline uint32_t cdcTxState(void) {
  USBD_CDC_HandleTypeDef* hcdc = (USBD_CDC_HandleTypeDef*)hUsbDeviceFS.pClassData;
  if (hcdc == 0) return 0;
  return *(volatile uint32_t*)&hcdc->TxState;
}

// Aguarda TX USB ocioso. true se ficou ocioso; false em timeout.
static bool cdcTxWaitIdle(uint32_t timeout) {
  while (cdcTxState() != 0) {
    if (--timeout == 0) return false;
  }
  return true;
}

SerialUSBCDC::SerialUSBCDC() : rxHead(0), rxTail(0) {}

void SerialUSBCDC::begin(unsigned long baud) {
  (void)baud;            // USB CDC nao tem baud rate; o RX e armado pela stack
  rxHead = rxTail = 0;
}

int SerialUSBCDC::available(void) {
  return (int)((rxHead - rxTail + RXBUF) % RXBUF);
}

int SerialUSBCDC::peek(void) {
  return (rxHead != rxTail) ? (int)rxRing[rxTail] : -1;
}

int SerialUSBCDC::read(void) {
  if (rxHead == rxTail) return -1;
  const uint8_t b = rxRing[rxTail];
  rxTail = (uint16_t)((rxTail + 1) % RXBUF);
  return (int)b;
}

void SerialUSBCDC::rxPush(const uint8_t* buf, uint32_t len) {
  for (uint32_t i = 0; i < len; i++) {
    const uint16_t next = (uint16_t)((rxHead + 1) % RXBUF);
    if (next == rxTail) break;       // cheio: descarta o restante (overrun)
    rxRing[rxHead] = buf[i];
    rxHead = next;
  }
}

size_t SerialUSBCDC::write(uint8_t b) {
  return write(&b, 1);
}

size_t SerialUSBCDC::write(const uint8_t* buf, size_t n) {
  if (n == 0) return 0;
  if (hUsbDeviceFS.pClassData == 0) return 0;   // USB nao pronta: descarta
  // Espera TX ocioso (buffer do chamador precisa permanecer valido ate o fim).
  if (!cdcTxWaitIdle(2000000UL)) return 0;
  if (CDC_Transmit_FS((uint8_t*)buf, (uint16_t)n) != USBD_OK) return 0;
  // Espera a USB completar a transmissao (buf permanece valido).
  (void)cdcTxWaitIdle(2000000UL);
  return n;
}

size_t SerialUSBCDC::availableForWrite(void) { return 255; }  // TX bloqueante: sempre "ha espaco"

void SerialUSBCDC::flush(void) {
  (void)cdcTxWaitIdle(2000000UL);
}

SerialUSBCDC UsbCdc;

// Ponte C (usada por usbd_cdc_if.c / CDC_Receive_FS, que e C).
extern "C" void usbcdc_rx_push(uint8_t* Buf, uint32_t Len) {
  UsbCdc.rxPush(Buf, Len);
}
