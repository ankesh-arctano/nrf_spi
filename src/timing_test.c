#include "timing_test.h"
#include "spi_ll.h"

#include <zephyr/kernel.h>
#include <cmsis_core.h>

void dwt_init(void)
{
    CoreDebug->DEMCR |=
        CoreDebug_DEMCR_TRCENA_Msk;

    DWT->CYCCNT = 0;

    DWT->CTRL |=
        DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t spi_cs_to_start_test(uint8_t reg)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = reg | 0x80;
    tx[1] = 0;

    uint32_t start;
    uint32_t stop;

    start = DWT->CYCCNT;

    spi_transfer(tx,
                 rx,
                 2);

    stop = DWT->CYCCNT;

    return stop - start;
}

uint32_t spi_miso_response_test(void)
{
    uint8_t tx[2];
    uint8_t rx[2];

    tx[0] = 0x8F;
    tx[1] = 0;

    uint32_t t1 =
        DWT->CYCCNT;

    spi_transfer(tx,
                 rx,
                 2);

    uint32_t t2 =
        DWT->CYCCNT;

    return t2 - t1;
}