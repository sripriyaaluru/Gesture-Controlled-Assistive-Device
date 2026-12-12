/*
 * relay.h - Two-channel relay module: IN1 (light) on P2.2, IN2 (fan) on P2.4.
 */
#ifndef RELAY_H
#define RELAY_H

typedef enum {
    RELAY_LIGHT = 0,
    RELAY_FAN   = 1
} relay_t;

void relay_init(void);              /* both relays OFF */
void relay_set(relay_t r, int on);

#endif /* RELAY_H */
