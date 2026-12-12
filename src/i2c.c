/*
 * i2c.c - Polled I2C1 master for the LPC1768.
 *
 * Pins : P0.19 = SDA1, P0.20 = SCL1 (PINSEL1 function 11)
 * Speed: 100 kHz  ->  I2SCLH = I2SCLL = PCLK / (2 * 100 kHz) = 125
 *
 * The driver follows the I2C state machine of the LPC17xx user manual
 * (UM10360, chapter 19): after each step the SI flag is set and I2STAT
 * holds a status code that tells what happened on the bus.
 */
#include <LPC17xx.h>
#include "config.h"
#include "i2c.h"

/* I2CONSET / I2CONCLR bits */
#define I2C_AA      (1u << 2)   /* assert acknowledge          */
#define I2C_SI      (1u << 3)   /* interrupt (state change)    */
#define I2C_STO     (1u << 4)   /* stop                        */
#define I2C_STA     (1u << 5)   /* start                       */
#define I2C_EN      (1u << 6)   /* interface enable            */

/* Status codes (master mode) */
#define ST_START        0x08u   /* START sent                  */
#define ST_RESTART      0x10u   /* repeated START sent         */
#define ST_SLAW_ACK     0x18u   /* SLA+W sent, ACK received    */
#define ST_DATA_W_ACK   0x28u   /* data sent, ACK received     */
#define ST_SLAR_ACK     0x40u   /* SLA+R sent, ACK received    */
#define ST_DATA_R_ACK   0x50u   /* data received, ACK returned */
#define ST_DATA_R_NACK  0x58u   /* data received, NACK returned*/

#define I2C_TIMEOUT     200000u /* polling loops before giving up */

static int wait_si(void)
{
    uint32_t t = I2C_TIMEOUT;
    while ((LPC_I2C1->I2CONSET & I2C_SI) == 0u) {
        if (--t == 0u) {
            return -1;
        }
    }
    return 0;
}

static int send_start(void)
{
    uint32_t st;

    LPC_I2C1->I2CONSET = I2C_STA;
    LPC_I2C1->I2CONCLR = I2C_SI;        /* needed for a repeated START */
    if (wait_si() != 0) {
        return -1;
    }
    LPC_I2C1->I2CONCLR = I2C_STA;

    st = LPC_I2C1->I2STAT;
    return (st == ST_START || st == ST_RESTART) ? 0 : -2;
}

static void send_stop(void)
{
    uint32_t t = I2C_TIMEOUT;

    LPC_I2C1->I2CONCLR = I2C_STA;
    LPC_I2C1->I2CONSET = I2C_STO;
    LPC_I2C1->I2CONCLR = I2C_SI | I2C_AA;
    while ((LPC_I2C1->I2CONSET & I2C_STO) != 0u && --t != 0u) {
        /* STO clears itself when the STOP has been sent */
    }
}

static int send_byte(uint8_t b, uint32_t expected_status)
{
    LPC_I2C1->I2DAT    = b;
    LPC_I2C1->I2CONCLR = I2C_SI;
    if (wait_si() != 0) {
        return -1;
    }
    return (LPC_I2C1->I2STAT == expected_status) ? 0 : -3;
}

static int recv_byte(uint8_t *b, int ack)
{
    if (ack) {
        LPC_I2C1->I2CONSET = I2C_AA;    /* ACK: more bytes wanted   */
    } else {
        LPC_I2C1->I2CONCLR = I2C_AA;    /* NACK: this is the last   */
    }
    LPC_I2C1->I2CONCLR = I2C_SI;
    if (wait_si() != 0) {
        return -1;
    }
    if (LPC_I2C1->I2STAT != (ack ? ST_DATA_R_ACK : ST_DATA_R_NACK)) {
        return -4;
    }
    *b = (uint8_t)LPC_I2C1->I2DAT;
    return 0;
}

void i2c1_init(uint32_t speed_hz)
{
    uint32_t half;

    LPC_SC->PCONP |= (1u << 19);                        /* PCI2C1: power I2C1 */

    /* P0.19 -> SDA1 (PINSEL1 bits 7:6 = 11), P0.20 -> SCL1 (bits 9:8 = 11) */
    LPC_PINCON->PINSEL1 |= (3u << 6) | (3u << 8);

    /* No on-chip pull-up/down (the GY-521 board has its own pull-ups):
     * PINMODE1 bits 7:6 and 9:8 = 10.                                    */
    LPC_PINCON->PINMODE1 = (LPC_PINCON->PINMODE1 & ~((3u << 6) | (3u << 8)))
                         | (2u << 6) | (2u << 8);

    /* I2C1 pins are normal GPIO pads, so they must be put in open-drain mode. */
    LPC_PINCON->PINMODE_OD0 |= (1u << 19) | (1u << 20);

    LPC_I2C1->I2CONCLR = I2C_AA | I2C_SI | I2C_STA | I2C_EN;

    half = PCLK_HZ / speed_hz / 2u;                     /* 125 for 100 kHz */
    LPC_I2C1->I2SCLH = half;
    LPC_I2C1->I2SCLL = half;

    LPC_I2C1->I2CONSET = I2C_EN;                        /* master mode     */
}

int i2c1_write_reg(uint8_t addr7, uint8_t reg, uint8_t value)
{
    int err = send_start();
    if (err == 0) err = send_byte((uint8_t)(addr7 << 1), ST_SLAW_ACK);
    if (err == 0) err = send_byte(reg,   ST_DATA_W_ACK);
    if (err == 0) err = send_byte(value, ST_DATA_W_ACK);
    send_stop();
    return err;
}

int i2c1_read_regs(uint8_t addr7, uint8_t reg, uint8_t *buf, uint32_t len)
{
    uint32_t i;
    int err;

    if (len == 0u) {
        return 0;
    }

    /* Write the register address ... */
    err = send_start();
    if (err == 0) err = send_byte((uint8_t)(addr7 << 1), ST_SLAW_ACK);
    if (err == 0) err = send_byte(reg, ST_DATA_W_ACK);

    /* ... then a repeated START and read the bytes back. */
    if (err == 0) err = send_start();
    if (err == 0) err = send_byte((uint8_t)((addr7 << 1) | 1u), ST_SLAR_ACK);

    for (i = 0u; err == 0 && i < len; i++) {
        err = recv_byte(&buf[i], (i + 1u) < len);   /* NACK the last byte */
    }

    send_stop();
    return err;
}
