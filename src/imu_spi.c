#include "imu_spi.h"

#include <string.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define IMU_NODE DT_ALIAS(lsm6ds0)

#if !DT_NODE_HAS_STATUS(IMU_NODE, okay)
#error "Missing okay lsm6ds0 devicetree alias"
#endif

#define IMU_WHO_AM_I_REG      0x0F
#define IMU_LSM6DS0_WHO_AM_I  0x68
#define IMU_LSM6DSO_WHO_AM_I  0x6C

#define IMU_CTRL1_XL          0x10
#define IMU_CTRL2_G           0x11
#define IMU_CTRL3_C           0x12
#define IMU_CTRL10_C          0x19
#define IMU_OUTX_L_G          0x22
#define IMU_TIMESTAMP0        0x40

#define LSM6_SPI_READ_BIT     0x80
#define IMU_SPI_OP            (SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_OP_MODE_MASTER)

static const struct spi_dt_spec imu_spi = SPI_DT_SPEC_GET(
    IMU_NODE,
    IMU_SPI_OP | SPI_MODE_CPOL | SPI_MODE_CPHA,
    0);

static uint8_t last_whoami;

static int imu_spi_transfer(uint8_t reg, uint8_t *data, size_t len, bool read)
{
    if (len > 16) {
        return -EINVAL;
    }

    uint8_t tx_buf[17] = { 0 };
    uint8_t rx_buf[17] = { 0 };

    tx_buf[0] = read ? (reg | LSM6_SPI_READ_BIT) : (reg & ~LSM6_SPI_READ_BIT);
    if (!read && (len > 0)) {
        memcpy(&tx_buf[1], data, len);
    }

    const struct spi_buf tx[] = { { .buf = tx_buf, .len = 1 + len } };
    const struct spi_buf rx[] = { { .buf = rx_buf, .len = 1 + len } };
    const struct spi_buf_set tx_set = { .buffers = tx, .count = 1 };
    const struct spi_buf_set rx_set = { .buffers = rx, .count = 1 };

    int ret = spi_transceive_dt(&imu_spi, &tx_set, &rx_set);
    if ((ret == 0) && read) {
        memcpy(data, &rx_buf[1], len);
    }

    return ret;
}

static int imu_read_reg_len(uint8_t reg, uint8_t *data, size_t len)
{
    return imu_spi_transfer(reg, data, len, true);
}

static int imu_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t data[1] = { value };

    return imu_spi_transfer(reg, data, sizeof(data), false);
}

static int imu_read_whoami(uint8_t *whoami)
{
    uint8_t raw = 0;
    int ret = imu_read_reg_len(IMU_WHO_AM_I_REG, &raw, 1);

    if (ret == 0) {
        *whoami = raw;
        last_whoami = raw;
        printk("WHO_AM_I data[0]=0x%02x\n", raw);
    }

    return ret;
}

static void imu_register_probe(void)
{
    static const uint8_t probe_regs[] = {
        IMU_WHO_AM_I_REG,
        IMU_CTRL1_XL,
        IMU_CTRL2_G,
        IMU_CTRL3_C,
        IMU_CTRL10_C,
        IMU_OUTX_L_G,
        IMU_TIMESTAMP0,
    };

    uint8_t val = 0;
    int ret;

    printk("IMU register probe start\n");

    for (size_t i = 0; i < ARRAY_SIZE(probe_regs); i++) {
        ret = imu_read_reg_len(probe_regs[i], &val, 1);
        if (ret) {
            printk("probe read reg 0x%02x failed: %d\n", probe_regs[i], ret);
        } else {
            printk("probe read reg 0x%02x -> 0x%02x\n", probe_regs[i], val);
        }
    }

    ret = imu_write_reg(IMU_CTRL3_C, 0x44);
    if (ret) {
        printk("probe write CTRL3_C failed: %d\n", ret);
    } else {
        ret = imu_read_reg_len(IMU_CTRL3_C, &val, 1);
        if (ret) {
            printk("probe readback CTRL3_C failed: %d\n", ret);
        } else {
            printk("probe readback CTRL3_C -> 0x%02x\n", val);
        }
    }

    printk("IMU register probe end\n");
}

uint8_t imu_spi_read_whoami(void)
{
    uint8_t whoami = last_whoami;

    (void)imu_read_whoami(&whoami);

    return whoami;
}

int imu_spi_init(void)
{
    int ret;
    uint8_t whoami = 0;

    if (!spi_is_ready_dt(&imu_spi)) {
        printk("SPI bus not ready\n");
        return -ENODEV;
    }

    printk("IMU SPI bus=%s sck=P1.13 miso=P1.11 mosi=P1.9 cs=P2.10\n", imu_spi.bus->name);

    ret = imu_read_whoami(&whoami);
    if (ret) {
        printk("WHO_AM_I read failed: %d, continuing anyway\n", ret);
        last_whoami = 0;
    }

    imu_register_probe();

    if ((last_whoami != IMU_LSM6DS0_WHO_AM_I) &&
        (last_whoami != IMU_LSM6DSO_WHO_AM_I)) {
        printk("Unexpected WHO_AM_I 0x%02x, continuing with register reads anyway\n", last_whoami);
    }

    ret = imu_write_reg(IMU_CTRL3_C, 0x44);
    if (ret) {
        printk("CTRL3_C write failed: %d\n", ret);
        return ret;
    }

    ret = imu_write_reg(IMU_CTRL1_XL, 0x60);
    if (ret) {
        printk("CTRL1_XL write failed: %d\n", ret);
        return ret;
    }

    ret = imu_write_reg(IMU_CTRL2_G, 0x60);
    if (ret) {
        printk("CTRL2_G write failed: %d\n", ret);
        return ret;
    }

    ret = imu_write_reg(IMU_CTRL10_C, 0x20);
    if (ret) {
        printk("CTRL10_C write failed: %d\n", ret);
        return ret;
    }

    k_msleep(20);

    return 0;
}

int imu_spi_read_sample(struct imu_sample *sample)
{
    uint8_t data[12] = { 0 };
    uint8_t timestamp[4] = { 0 };
    int ret = imu_read_reg_len(IMU_OUTX_L_G, data, sizeof(data));

    if (ret) {
        return ret;
    }

    ret = imu_read_reg_len(IMU_TIMESTAMP0, timestamp, sizeof(timestamp));
    if (ret) {
        return ret;
    }

    sample->gyro.x = (int16_t)(data[0] | (data[1] << 8));
    sample->gyro.y = (int16_t)(data[2] | (data[3] << 8));
    sample->gyro.z = (int16_t)(data[4] | (data[5] << 8));

    sample->accel.x = (int16_t)(data[6] | (data[7] << 8));
    sample->accel.y = (int16_t)(data[8] | (data[9] << 8));
    sample->accel.z = (int16_t)(data[10] | (data[11] << 8));
    sample->timestamp = (uint32_t)(timestamp[0] | (timestamp[1] << 8) |
                                   (timestamp[2] << 16) | (timestamp[3] << 24));

    return 0;
}
