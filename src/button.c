/*
 * button.c - Push button on P2.12 (EINT2, falling edge).
 *
 * Wiring: one terminal to P2.12, the other to GND. The on-chip pull-up
 * keeps the pin HIGH; pressing pulls it LOW and fires EINT2.
 *
 * Debounce:
 *   IDLE          --EINT2 edge-->           PENDING
 *   PENDING       --still LOW after 40 ms-> PRESSED (press reported)
 *                 --HIGH again-----------> IDLE    (just a glitch)
 *   PRESSED       --pin HIGH-------------> RELEASING
 *   RELEASING     --HIGH for 60 ms-------> IDLE
 *                 --LOW again------------> PRESSED (contact bounce)
 * Edges that arrive while not IDLE are ignored, so contact bounce on
 * press or release cannot produce a second press.
 */
#include <LPC17xx.h>
#include "config.h"
#include "timer.h"
#include "button.h"

#define EINT2_BIT   (1u << 2)

typedef enum { BTN_IDLE, BTN_PENDING, BTN_PRESSED, BTN_RELEASING } btn_state_t;

static volatile btn_state_t s_state = BTN_IDLE;
static volatile uint32_t    s_t0;
static volatile uint8_t     s_press;

static int pin_is_low(void)
{
    /* FIOPIN reads the pin level even while it is in EINT2 mode. */
    return (LPC_GPIO2->FIOPIN & (1u << BUTTON_PIN)) == 0u;
}

void button_init(void)
{
    NVIC_DisableIRQ(EINT2_IRQn);

    LPC_SC->EXTMODE  |=  EINT2_BIT;                         /* edge sensitive  */
    LPC_SC->EXTPOLAR &= ~EINT2_BIT;                         /* falling edge    */

    /* P2.12: PINMODE4 bits 25:24 = 00 (pull-up), PINSEL4 bits 25:24 = 01 (EINT2) */
    LPC_PINCON->PINMODE4 &= ~(3u << (BUTTON_PIN * 2u));
    LPC_PINCON->PINSEL4   = (LPC_PINCON->PINSEL4 & ~(3u << (BUTTON_PIN * 2u)))
                          | (1u << (BUTTON_PIN * 2u));

    LPC_SC->EXTINT = EINT2_BIT;                             /* clear any flag  */

    NVIC_SetPriority(EINT2_IRQn, 3u);
    NVIC_EnableIRQ(EINT2_IRQn);
}

void EINT2_IRQHandler(void)
{
    LPC_SC->EXTINT = EINT2_BIT;                             /* clear flag      */

    if (s_state == BTN_IDLE) {
        s_state = BTN_PENDING;
        s_t0    = millis();
    }
}

void button_poll(void)
{
    uint32_t now = millis();

    switch (s_state) {
    case BTN_PENDING:
        if (!pin_is_low()) {
            s_state = BTN_IDLE;                             /* glitch          */
        } else if ((uint32_t)(now - s_t0) >= BUTTON_CONFIRM_MS) {
            s_press = 1u;
            s_state = BTN_PRESSED;
        }
        break;

    case BTN_PRESSED:
        if (!pin_is_low()) {
            s_state = BTN_RELEASING;
            s_t0    = now;
        }
        break;

    case BTN_RELEASING:
        if (pin_is_low()) {
            s_state = BTN_PRESSED;                          /* bounce          */
        } else if ((uint32_t)(now - s_t0) >= BUTTON_RELEASE_MS) {
            LPC_SC->EXTINT = EINT2_BIT;                     /* drop stale edge */
            s_state = BTN_IDLE;
        }
        break;

    case BTN_IDLE:
    default:
        break;
    }
}

int button_take_press(void)
{
    int p;

    __disable_irq();
    p       = (int)s_press;
    s_press = 0u;
    __enable_irq();

    return p;
}
