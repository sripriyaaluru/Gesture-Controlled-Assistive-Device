/*
 * buzzer.h - Active buzzer driven through a BC547 transistor on P2.3.
 */
#ifndef BUZZER_H
#define BUZZER_H

void buzzer_init(void);
void buzzer_set(int on);

#endif /* BUZZER_H */
