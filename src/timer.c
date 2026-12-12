/*
 * timer.c - Timer0 generates an interrupt every SAMPLE_PERIOD_MS (20 ms).
 *
 * The interrupt routine is kept short: it only advances the millisecond
 * counter and raises a "sample due" flag. The main loop sees the flag and
 * reads the MPU-6050 over I2C, so slow I2C traffic never runs inside an
 * interrupt.
 */
#include <LPC17xx.h>
#include "config.h"
#include "timer.h"

static volatile uint32_t s_ms;
static volatile uint8_t  s_tick;
static uint32_t          s_period_ms = 1u;

void timer0_init(uint32_t period_ms)
{
    s_period_ms = period_ms;
    s_ms   = 0u;
    s_tick = 0u;

    LPC_SC->PCONP |= (1u << 1);                         /* PCTIM0: power Timer0 */

    LPC_TIM0->TCR  = 0x02u;                             /* reset                */
    LPC_TIM0->CTCR = 0x00u;                             /* timer mode           */
    LPC_TIM0->PR   = 0u;                                /* count every PCLK     */
    LPC_TIM0->MR0  = (PCLK_HZ / 1000u) * period_ms - 1u;/* 25 000 * 20 - 1      */
    LPC_TIM0->MCR  = 0x03u;                             /* MR0: interrupt+reset */
    LPC_TIM0->IR   = 0x3Fu;                             /* clear old flags      */

    NVIC_SetPriority(TIMER0_IRQn, 2u);
    NVIC_EnableIRQ(TIMER0_IRQn);

    LPC_TIM0->TCR  = 0x01u;                             /* start                */
}

void TIMER0_IRQHandler(void)
{
    LPC_TIM0->IR = 0x01u;           /* clear MR0 interrupt flag */
    s_ms += s_period_ms;
    s_tick = 1u;
}

uint32_t millis(void)
{
    return s_ms;                    /* 32-bit read is atomic on Cortex-M3 */
}

int timer0_take_tick(void)
{
    int due;

    __disable_irq();
    due    = (int)s_tick;
    s_tick = 0u;
    __enable_irq();

    return due;
}

int timer0_tick_pending(void)
{
    return (int)s_tick;
}
