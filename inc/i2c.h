/*
 * i2c.h - Polled I2C1 master driver (P0.19 = SDA1, P0.20 = SCL1).
 *
 * All functions return 0 on success and a negative value on error
 * (no acknowledge, bus timeout, unexpected status).
 */
#ifndef I2C_H
#define I2C_H

#include <stdint.h>

void i2c1_init(uint32_t speed_hz);
int  i2c1_write_reg(uint8_t addr7, uint8_t reg, uint8_t value);
int  i2c1_read_regs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint32_t len);

#endif /* I2C_H */
