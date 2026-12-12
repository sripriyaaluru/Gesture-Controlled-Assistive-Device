/*
 * timer.h - Timer0 periodic interrupt (20 ms sampling tick) and a
 * millisecond counter.
 */
#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void     timer0_init(uint32_t period_ms);

/* Milliseconds since timer0_init(), in steps of the tick period. */
uint32_t millis(void);

/* Returns 1 once for every Timer0 tick (then clears the flag). */
int      timer0_take_tick(void);

/* Returns 1 if a tick is waiting, without clearing it. */
int      timer0_tick_pending(void);

#endif /* TIMER_H */
