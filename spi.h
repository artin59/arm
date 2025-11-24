#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stddef.h>

#define SPI_4WIRE 0
#define SPI_3WIRE 1

void spi_init(void);

void spi_transceive(const uint8_t *tx, uint8_t *rx, size_t len);

void spi_mode(int mode);

#endif
