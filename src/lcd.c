/*
 * lcd.c - 16x2 HD44780 LCD driver, 4-bit interface.
 *
 * D4..D7 -> P0.23..P0.26, RS -> P0.27, EN -> P0.28, R/W -> GND.
 *
 * Note: P0.27 and P0.28 are true open-drain pins on the LPC1768 (they are
 * also SDA0/SCL0). As outputs they can only pull LOW, so RS and EN need
 * pull-up resistors (4.7 k to 10 k). Lab boards that already have the LCD
 * on these pins include them; add them yourself on a bare board.
 */
#include <LPC17xx.h>
#include "config.h"
#include "delay.h"
#include "lcd.h"

#define LCD_DATA_MASK   (0x0Fu << LCD_D4_PIN)
#define LCD_RS          (1u << LCD_RS_PIN)
#define LCD_EN          (1u << LCD_EN_PIN)

/* HD44780 commands */
#define CMD_CLEAR           0x01u
#define CMD_ENTRY_INC       0x06u
#define CMD_DISPLAY_ON      0x0Cu   /* display on, cursor off, blink off */
#define CMD_FUNC_4BIT_2LINE 0x28u
#define CMD_SET_DDRAM       0x80u

static void lcd_pulse_enable(void)
{
    LPC_GPIO0->FIOSET = LCD_EN;
    delay_us(1u);                       /* EN high >= 450 ns */
    LPC_GPIO0->FIOCLR = LCD_EN;
    delay_us(1u);
}

static void lcd_write_nibble(uint8_t nibble)
{
    LPC_GPIO0->FIOCLR = LCD_DATA_MASK;
    LPC_GPIO0->FIOSET = ((uint32_t)(nibble & 0x0Fu)) << LCD_D4_PIN;
    lcd_pulse_enable();
}

static void lcd_write_byte(uint8_t value, int is_data)
{
    if (is_data) {
        LPC_GPIO0->FIOSET = LCD_RS;
    } else {
        LPC_GPIO0->FIOCLR = LCD_RS;
    }
    lcd_write_nibble((uint8_t)(value >> 4));
    lcd_write_nibble((uint8_t)(value & 0x0Fu));
    delay_us(50u);                      /* most commands take 37 us */
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_write_byte(cmd, 0);
    if (cmd == CMD_CLEAR || cmd == 0x02u) {
        delay_ms(2u);                   /* clear / home take 1.52 ms */
    }
}

void lcd_init(void)
{
    /* P0.23 .. P0.28 as GPIO: PINSEL1 bits 25:14 = 0 */
    LPC_PINCON->PINSEL1 &= ~(0xFFFu << 14);

    LPC_GPIO0->FIOCLR  = LCD_DATA_MASK | LCD_RS | LCD_EN;
    LPC_GPIO0->FIODIR |= LCD_DATA_MASK | LCD_RS | LCD_EN;

    delay_ms(20u);                      /* power-on wait (> 15 ms) */

    /* Reset sequence to force 4-bit mode (HD44780 datasheet, fig. 24) */
    lcd_write_nibble(0x03u);  delay_ms(5u);
    lcd_write_nibble(0x03u);  delay_us(150u);
    lcd_write_nibble(0x03u);  delay_us(150u);
    lcd_write_nibble(0x02u);  delay_us(150u);

    lcd_cmd(CMD_FUNC_4BIT_2LINE);
    lcd_cmd(CMD_DISPLAY_ON);
    lcd_cmd(CMD_ENTRY_INC);
    lcd_cmd(CMD_CLEAR);
}

void lcd_clear(void)
{
    lcd_cmd(CMD_CLEAR);
}

void lcd_goto(uint8_t row, uint8_t col)
{
    uint8_t addr = (uint8_t)((row ? 0x40u : 0x00u) + col);
    lcd_cmd((uint8_t)(CMD_SET_DDRAM | addr));
}

void lcd_putc(char c)
{
    lcd_write_byte((uint8_t)c, 1);
}

void lcd_puts(const char *s)
{
    while (*s != '\0') {
        lcd_putc(*s++);
    }
}

void lcd_print_line(uint8_t row, const char *s)
{
    uint8_t col = 0u;

    lcd_goto(row, 0u);
    while (col < LCD_COLS && s[col] != '\0') {
        lcd_putc(s[col]);
        col++;
    }
    while (col < LCD_COLS) {
        lcd_putc(' ');
        col++;
    }
}
