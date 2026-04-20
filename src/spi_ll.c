#include "spi_ll.h"

#include <stdint.h>
#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define LSM6DS0_NODE DT_ALIAS(lsm6ds0)

#if !DT_NODE_HAS_STATUS(LSM6DS0_NODE, okay)
#error "Missing okay lsm6ds0 devicetree alias"
#endif

static const struct spi_dt_spec lsm6ds0_spi =
    SPI_DT_SPEC_GET(LSM6DS0_NODE,
                    SPI_WORD_SET(8) | SPI_TRANSFER_MSB,
                    0);

void cs_low(void)
{
}

void cs_high(void)
{
}

void spi_init(void)
{
    if (!spi_is_ready_dt(&lsm6ds0_spi)) {
        printk("LSM6DS0 SPI bus is not ready\n");
    }
}

void spi_transfer(uint8_t *tx,
                  uint8_t *rx,
                  uint32_t len)
{
    const struct spi_buf tx_buf = {
        .buf = tx,
        .len = len,
    };
    const struct spi_buf rx_buf = {
        .buf = rx,
        .len = len,
    };
    const struct spi_buf_set tx_set = {
        .buffers = &tx_buf,
        .count = 1,
    };
    const struct spi_buf_set rx_set = {
        .buffers = &rx_buf,
        .count = 1,
    };

    memset(rx,
           0,
           len);

    int ret = spi_transceive_dt(&lsm6ds0_spi,
                                &tx_set,
                                &rx_set);
    if (ret) {
        printk("SPI transfer failed: %d\n",
               ret);
    }
}
