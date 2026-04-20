#ifndef LSM6_H
#define LSM6_H

#include <stdint.h>

struct lsm6_axis_data {
    int16_t x;
    int16_t y;
    int16_t z;
};

struct lsm6_sample {
    struct lsm6_axis_data accel;
    struct lsm6_axis_data gyro;
};

void lsm6_init(void);

uint8_t lsm6_read_reg(uint8_t reg);

void lsm6_write_reg(uint8_t reg,
                    uint8_t val);

void lsm6_burst_read(uint8_t start_reg,
                     uint8_t *buffer,
                     uint32_t length);

void lsm6_read_sample(struct lsm6_sample *sample);

void lsm6_whoami_stability_test(void);

#endif
