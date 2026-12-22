/**
 * SerialUSBCDC.h - Stream serial sobre USB CDC (Virtual COM Port).
 *
 * Porta SECUNDARIA do Speeduino (pSecondarySerial) - TunerStudio via USB
 * nativo (PA11=DM / PA12=DP), usando a stack USB CDC gerada pelo CubeMX
 * (USB_DEVICE/App/usbd_cdc_if).
 *
 * RX: CDC_Receive_FS (contexto de ISR do USB) -> usbcdc_rx_push -> ring
 *     buffer lock-free (SPSC: rxHead=ISR, rxTail=main).
 * TX: CDC_Transmit_FS bloqueante (aguarda o TX USB completar, com timeout).
 */
#ifndef SERIALUSBCDC_H
#define SERIALUSBCDC_H

#include <stdint.h>
#include <stddef.h>
#include "stm32_core.h"   // Stream

class SerialUSBCDC : public Stream {
public:
  SerialUSBCDC();
  virtual void     begin(unsigned long baud) override;  // USB nao tem baud; reseta o ring
  virtual int      available(void) override;
  virtual int      peek(void) override;
  virtual int      read(void) override;
  virtual size_t   write(uint8_t b) override;
  virtual size_t   write(const uint8_t* buf, size_t n) override;
  virtual size_t   availableForWrite(void) override;
  virtual void     flush(void) override;
  void rxPush(const uint8_t* buf, uint32_t len);   // chamado no contexto de ISR (usbcdc_rx_push)
private:
  enum { RXBUF = 1024 };
  uint8_t            rxRing[RXBUF];
  volatile uint16_t  rxHead;   // escrito so pelo ISR (rxPush)
  volatile uint16_t  rxTail;   // escrito so pelo main (read)
};

extern SerialUSBCDC UsbCdc;

// Chamado por usbd_cdc_if.c (CDC_Receive_FS, USER CODE 6). Linkagem C.
extern "C" void usbcdc_rx_push(uint8_t* Buf, uint32_t Len);

#endif // SERIALUSBCDC_H
