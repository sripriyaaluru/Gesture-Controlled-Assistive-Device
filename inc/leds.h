/*
 * leds.h - Eight status LEDs on P0.4 .. P0.11.
 */
#ifndef LEDS_H
#define LEDS_H

#include <stdint.h>

void leds_init(void);

/* Bit n of mask drives LED n (LED 0 = P0.4 ... LED 7 = P0.11). */
void leds_write(uint8_t mask);

#endif /* LEDS_H */
