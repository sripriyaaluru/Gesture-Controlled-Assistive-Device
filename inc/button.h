/*
 * button.h - Push button on P2.12 using external interrupt EINT2.
 *
 * The falling edge is caught by the EINT2 interrupt; button_poll(),
 * called from the main loop, confirms the press (debounce) and waits for
 * release before the next press is accepted.
 */
#ifndef BUTTON_H
#define BUTTON_H

void button_init(void);
void button_poll(void);

/* Returns 1 once for every confirmed press. */
int  button_take_press(void);

#endif /* BUTTON_H */
