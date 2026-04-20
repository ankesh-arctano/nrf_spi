
#include "imu_spi.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

int main(void)
{
    printk("SPI LSM6 TEST\n");

    int ret = imu_spi_init();
    if (ret) {
        printk("IMU init failed: %d\n",
               ret);
        return ret;
    }

    while (1)
    {
        struct imu_sample sample = { 0 };

        ret = imu_spi_read_sample(&sample);
         if (ret) {
             printk("time_ms=%lld sample_read_failed=%d WHO_AM_I=0x%02x\n",
                 k_uptime_get(),
                 ret,
                 imu_spi_read_whoami());
             k_msleep(1000);
             continue;
         }

         printk("time_ms=%lld WHO_AM_I=0x%02x ts=%u accel x=%d y=%d z=%d gyro x=%d y=%d z=%d\n",
             k_uptime_get(),
             imu_spi_read_whoami(),
             sample.timestamp,
             sample.accel.x,
             sample.accel.y,
             sample.accel.z,
             sample.gyro.x,
             sample.gyro.y,
             sample.gyro.z);

        k_msleep(1000);
    }
return 0;
}
