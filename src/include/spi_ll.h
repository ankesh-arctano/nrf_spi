#ifndef SPI_LL_H
#define SPI_LL_H

#include <stdint.h>

void spi_init(void);

void spi_transfer(uint8_t *tx,
                  uint8_t *rx,
                  uint32_t len);

void cs_low(void);
void cs_high(void);

#endif