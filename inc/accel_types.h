/*
 * accel_types.h - Raw accelerometer sample shared by the MPU-6050 driver
 * and the (hardware-independent) gesture recogniser.
 */
#ifndef ACCEL_TYPES_H
#define ACCEL_TYPES_H

#include <stdint.h>

typedef struct {
    int16_t x;   /* raw ACCEL_XOUT */
    int16_t y;   /* raw ACCEL_YOUT */
    int16_t z;   /* raw ACCEL_ZOUT */
} accel_raw_t;

#endif /* ACCEL_TYPES_H */
