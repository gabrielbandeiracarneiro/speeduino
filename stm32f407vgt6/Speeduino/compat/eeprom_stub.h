/**
 * eeprom_stub.h - Stub de tipos de EEPROM para a Fase 1.
 *
 * O storage real (flash W25Q16 via SPI1 / SPIAsEEPROM) entra na Fase 2.
 * Aqui apenas o tipo de endereco para globals.h/storage.cpp compilarem.
 */
#ifndef EEPROM_STUB_H
#define EEPROM_STUB_H

#include <stdint.h>

typedef uint16_t eeprom_address_t;

// Classe minima usada apenas para satisfaz referencias de compilacao.
// O objeto EEPROM real e o stub do shim (Arduino.h) na Fase 1.
class EepromStubClass {
public:
  bool begin(size_t sz = 0) { (void)sz; return true; }
  uint8_t read(eeprom_address_t a) { (void)a; return 0; }
  void write(eeprom_address_t a, uint8_t v) { (void)a; (void)v; }
  bool commit() { return true; }
};

#endif // EEPROM_STUB_H
