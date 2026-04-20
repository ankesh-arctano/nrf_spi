#ifndef IMU_SPI_H
#define IMU_SPI_H

#include <stdint.h>

struct imu_axis_data {
    int16_t x;
    int16_t y;
    int16_t z;
};

struct imu_sample {
    struct imu_axis_data accel;
    struct imu_axis_data gyro;
    uint32_t timestamp;
};

int imu_spi_init(void);
int imu_spi_read_sample(struct imu_sample *sample);
uint8_t imu_spi_read_whoami(void);

#endif
