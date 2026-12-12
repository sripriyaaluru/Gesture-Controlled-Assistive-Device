/*
 * delay.c - Blocking delays based on Timer1.
 *
 * Timer1 runs freely with a prescaler that makes TC count once per
 * microsecond. A delay just waits until TC has moved on by the required
 * number of counts (unsigned subtraction handles the wrap-around).
 */
#include <LPC17xx.h>
#include "config.h"
#include "delay.h"

void delay_init(void)
{
    LPC_SC->PCONP |= (1u << 2);                 /* PCTIM1: power Timer1       */

    LPC_TIM1->TCR  = 0x02u;                     /* hold counter in reset      */
    LPC_TIM1->CTCR = 0x00u;                     /* timer mode (count PCLK)    */
    LPC_TIM1->PR   = (PCLK_HZ / 1000000u) - 1u; /* 25 MHz / 25 = 1 MHz        */
    LPC_TIM1->MCR  = 0x00u;                     /* no match actions           */
    LPC_TIM1->TCR  = 0x01u;                     /* start, free running        */
}

void delay_us(uint32_t us)
{
    uint32_t start = LPC_TIM1->TC;
    while ((uint32_t)(LPC_TIM1->TC - start) < us) {
        /* wait */
    }
}

void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_us(1000u);
    }
}
