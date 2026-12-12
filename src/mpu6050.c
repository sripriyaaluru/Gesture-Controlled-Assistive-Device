/*
 * mpu6050.c - MPU-6050 (GY-521) accelerometer driver.
 *
 * Only the accelerometer is used: tilt is worked out from the direction
 * of gravity, and a shake from the size of the acceleration.
 */
#include "config.h"
#include "i2c.h"
#include "delay.h"
#include "mpu6050.h"

#define REG_SMPLRT_DIV      0x19u
#define REG_CONFIG          0x1Au
#define REG_ACCEL_CONFIG    0x1Cu
#define REG_ACCEL_XOUT_H    0x3Bu
#define REG_PWR_MGMT_1      0x6Bu
#define REG_WHO_AM_I        0x75u

static uint8_t s_who_am_i;

int mpu6050_init(void)
{
    s_who_am_i = 0u;

    if (i2c1_read_regs(MPU6050_ADDR, REG_WHO_AM_I, &s_who_am_i, 1u) != 0) {
        return -1;                          /* no ACK: wiring / address */
    }
    /* A genuine MPU-6050 returns 0x68. Many low-cost GY-521 boards carry a
     * compatible chip that returns another value (0x70, 0x72, 0x98 ...),
     * so only an obviously dead bus is rejected here.                   */
    if (s_who_am_i == 0x00u || s_who_am_i == 0xFFu) {
        return -2;
    }

    /* Wake up: clear the SLEEP bit (write 0x00 to PWR_MGMT_1). */
    if (i2c1_write_reg(MPU6050_ADDR, REG_PWR_MGMT_1, 0x00u) != 0) return -3;
    delay_ms(50u);

    /* Digital low-pass filter about 44 Hz, output rate 1 kHz / (1 + 19) = 50 Hz. */
    if (i2c1_write_reg(MPU6050_ADDR, REG_CONFIG,     0x03u) != 0) return -4;
    if (i2c1_write_reg(MPU6050_ADDR, REG_SMPLRT_DIV, 19u)   != 0) return -5;

    /* +/-4 g full scale (8192 LSB/g). +/-2 g would clip the shake peaks. */
    if (i2c1_write_reg(MPU6050_ADDR, REG_ACCEL_CONFIG, 0x08u) != 0) return -6;

    return 0;
}

int mpu6050_read_accel(accel_raw_t *a)
{
    uint8_t b[6];

    if (i2c1_read_regs(MPU6050_ADDR, REG_ACCEL_XOUT_H, b, 6u) != 0) {
        return -1;
    }
    a->x = (int16_t)(((uint16_t)b[0] << 8) | b[1]);
    a->y = (int16_t)(((uint16_t)b[2] << 8) | b[3]);
    a->z = (int16_t)(((uint16_t)b[4] << 8) | b[5]);
    return 0;
}

uint8_t mpu6050_who_am_i(void)
{
    return s_who_am_i;
}
