#include "lsm6.h"
#include "spi_ll.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define LSM6_WHO_AM_I 0x0F

#define LSM6_CTRL1_G   0x10
#define LSM6_CTRL6_XL  0x20
#define LSM6_CTRL8     0x22
#define LSM6_OUT_X_L_G 0x18

#define LSM6_WHO_AM_I_EXPECTED 0x68

static uint8_t tx_buf[64] __aligned(4);
static uint8_t rx_buf[64] __aligned(4);

uint8_t lsm6_read_reg(uint8_t reg)
{
    tx_buf[0] = reg | 0x80;
    tx_buf[1] = 0;

    spi_transfer(tx_buf,
                 rx_buf,
                 2);

    return rx_buf[1];
}

void lsm6_write_reg(uint8_t reg,
                    uint8_t val)
{
    tx_buf[0] = reg & 0x7F;
    tx_buf[1] = val;

    spi_transfer(tx_buf,
                 rx_buf,
                 2);
}

void lsm6_burst_read(uint8_t start_reg,
                     uint8_t *buffer,
                     uint32_t length)
{
    tx_buf[0] = start_reg | 0x80;

    for(int i=1;i<=length;i++)
        tx_buf[i] = 0;

    spi_transfer(tx_buf,
                 rx_buf,
                 length+1);

    for(int i=0;i<length;i++)
        buffer[i] = rx_buf[i+1];
}

void lsm6_init(void)
{
    uint8_t whoami =
        lsm6_read_reg(LSM6_WHO_AM_I);

    printk("LSM6DS0 WHO_AM_I=0x%02x\n",
           whoami);

    if (whoami != LSM6_WHO_AM_I_EXPECTED) {
        printk("Unexpected LSM6DS0 ID, expected 0x%02x\n",
               LSM6_WHO_AM_I_EXPECTED);
    }

    /* Block data update and register auto-increment. */
    lsm6_write_reg(LSM6_CTRL8,
                   0x44);

    /* Gyro: 119 Hz, 245 dps. */
    lsm6_write_reg(LSM6_CTRL1_G,
                   0x60);

    /* Accelerometer: 119 Hz, +/-2 g. */
    lsm6_write_reg(LSM6_CTRL6_XL,
                   0x60);
}

void lsm6_read_sample(struct lsm6_sample *sample)
{
    uint8_t data[12] = { 0 };

    lsm6_burst_read(LSM6_OUT_X_L_G,
                    data,
                    sizeof(data));

    sample->gyro.x = (int16_t)(data[0] | (data[1] << 8));
    sample->gyro.y = (int16_t)(data[2] | (data[3] << 8));
    sample->gyro.z = (int16_t)(data[4] | (data[5] << 8));

    sample->accel.x = (int16_t)(data[6] | (data[7] << 8));
    sample->accel.y = (int16_t)(data[8] | (data[9] << 8));
    sample->accel.z = (int16_t)(data[10] | (data[11] << 8));
}

void lsm6_whoami_stability_test(void)
{
    int pass=0;
    int fail=0;

    for(int i=0;i<1000;i++)
    {
        uint8_t id =
            lsm6_read_reg(LSM6_WHO_AM_I);

        if(id == LSM6_WHO_AM_I_EXPECTED)
            pass++;
        else
            fail++;
    }

    printk("WHO PASS=%d FAIL=%d\n",
           pass,
           fail);
}
