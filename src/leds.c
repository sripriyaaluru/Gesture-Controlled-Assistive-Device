/*
 * leds.c - Eight status LEDs on P0.4 .. P0.11.
 */
#include <LPC17xx.h>
#include "config.h"
#include "leds.h"

#define LED_MASK    (0xFFu << LED_FIRST_PIN)

void leds_init(void)
{
    /* P0.4 .. P0.11 as GPIO: PINSEL0 bits 23:8 = 0 */
    LPC_PINCON->PINSEL0 &= ~(0xFFFFu << 8);
    LPC_GPIO0->FIODIR   |= LED_MASK;
    leds_write(0u);
}

void leds_write(uint8_t mask)
{
    uint32_t on  = ((uint32_t)mask << LED_FIRST_PIN) & LED_MASK;
    uint32_t off = (~on) & LED_MASK;

#if LED_ACTIVE_LOW
    LPC_GPIO0->FIOCLR = on;
    LPC_GPIO0->FIOSET = off;
#else
    LPC_GPIO0->FIOSET = on;
    LPC_GPIO0->FIOCLR = off;
#endif
}
