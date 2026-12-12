/*
 * mpu6050.h - MPU-6050 accelerometer driver (I2C1).
 */
#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>
#include "accel_types.h"

/* Wakes the sensor and sets +/-4 g, 44 Hz low-pass, 50 Hz sample rate.
 * Returns 0 if the sensor answered, negative if it did not.          */
int     mpu6050_init(void);

/* Reads ACCEL_XOUT_H .. ACCEL_ZOUT_L (registers 0x3B - 0x40). */
int     mpu6050_read_accel(accel_raw_t *a);

/* WHO_AM_I value read during the last mpu6050_init() (0x68 for a genuine part). */
uint8_t mpu6050_who_am_i(void);

#endif /* MPU6050_H */
