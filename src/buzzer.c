/*
 * buzzer.c - 5 V active buzzer switched by a BC547 (base via 1 k from P2.3).
 * P2.3 HIGH -> transistor ON -> buzzer sounds.
 */
#include <LPC17xx.h>
#include "config.h"
#include "buzzer.h"

void buzzer_init(void)
{
    LPC_PINCON->PINSEL4 &= ~(3u << (BUZZER_PIN * 2u));  /* P2.3 as GPIO */
    LPC_GPIO2->FIOCLR    = (1u << BUZZER_PIN);
    LPC_GPIO2->FIODIR   |= (1u << BUZZER_PIN);
}

void buzzer_set(int on)
{
    if (on) {
        LPC_GPIO2->FIOSET = (1u << BUZZER_PIN);
    } else {
        LPC_GPIO2->FIOCLR = (1u << BUZZER_PIN);
    }
}
