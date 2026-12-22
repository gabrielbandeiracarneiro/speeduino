/**
 * SPI.h - redireciona para o shim Arduino (que define SPIShim + SPI).
 * Necesario porque acc_mc33810.h e outros fazem #include <SPI.h>.
 */
#ifndef SPI_H_SHIM
#define SPI_H_SHIM
#include "stm32_core.h"
#endif // SPI_H_SHIM
