/*
 * lcd.h - 16x2 character LCD (HD44780) in 4-bit mode.
 */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>

#define LCD_COLS 16u

void lcd_init(void);
void lcd_clear(void);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_putc(char c);
void lcd_puts(const char *s);

/* Writes a whole row, padding with spaces (no flicker from clearing). */
void lcd_print_line(uint8_t row, const char *s);

#endif /* LCD_H */
