#ifndef TIMING_TEST_H
#define TIMING_TEST_H

#include <stdint.h>

void dwt_init(void);

uint32_t spi_cs_to_start_test(uint8_t reg);

uint32_t spi_miso_response_test(void);

#endif