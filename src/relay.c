/*
 * relay.c - Two-channel 5 V relay module.
 *   Relay 1 (light) : IN1 -> P2.2
 *   Relay 2 (fan)   : IN2 -> P2.4
 *
 * Most low-cost relay modules switch ON when IN is pulled LOW
 * (RELAY_ACTIVE_LOW = 1 in config.h). The "OFF" level is written before
 * the pins are made outputs so the relays do not click at power-up.
 */
#include <LPC17xx.h>
#include "config.h"
#include "relay.h"

static uint32_t relay_bit(relay_t r)
{
    return (r == RELAY_LIGHT) ? (1u << RELAY_LIGHT_PIN) : (1u << RELAY_FAN_PIN);
}

void relay_set(relay_t r, int on)
{
    int level_high = RELAY_ACTIVE_LOW ? !on : on;

    if (level_high) {
        LPC_GPIO2->FIOSET = relay_bit(r);
    } else {
        LPC_GPIO2->FIOCLR = relay_bit(r);
    }
}

void relay_init(void)
{
    /* P2.2 and P2.4 as GPIO: PINSEL4 bits 5:4 and 9:8 = 0 */
    LPC_PINCON->PINSEL4 &= ~((3u << 4) | (3u << 8));

    relay_set(RELAY_LIGHT, 0);
    relay_set(RELAY_FAN, 0);
    LPC_GPIO2->FIODIR |= (1u << RELAY_LIGHT_PIN) | (1u << RELAY_FAN_PIN);
    relay_set(RELAY_LIGHT, 0);
    relay_set(RELAY_FAN, 0);
}
