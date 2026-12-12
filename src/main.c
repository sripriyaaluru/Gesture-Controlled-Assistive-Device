/*
 * main.c - Gesture-Controlled Assistive Device
 *
 * A wearable MPU-6050 on the hand is read every 20 ms by the LPC1768.
 * Five predefined hand movements are turned into commands:
 *
 *   Tilt right     -> Light ON           Tilt forward  -> Fan ON
 *   Tilt left      -> Light OFF          Tilt backward -> Fan OFF
 *   Rapid shake    -> Emergency alert (buzzer + blinking LEDs + LCD)
 *   Hand flat      -> no action, ready for the next gesture
 *
 * Push button (EINT2): locks / unlocks gesture control, and cancels an
 * active emergency alert.
 *
 * Feedback: 16x2 LCD (gesture + light/fan state), 8 LEDs, buzzer beep.
 */
#include <LPC17xx.h>
#include "config.h"
#include "delay.h"
#include "timer.h"
#include "i2c.h"
#include "mpu6050.h"
#include "gesture.h"
#include "lcd.h"
#include "leds.h"
#include "relay.h"
#include "buzzer.h"
#include "button.h"

/* ------------------------------------------------------------------ */
/* Application state                                                   */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t   light_on;
    uint8_t   fan_on;
    uint8_t   control_enabled;  /* toggled by the push button          */
    uint8_t   emergency;        /* set by a shake, cleared by button   */
    uint8_t   sensor_fault;
    gesture_t last_gesture;
    uint8_t   lcd_dirty;        /* redraw the LCD on the next loop     */
    uint32_t  beep_until_ms;
    uint32_t  blink_next_ms;
    uint8_t   blink_on;
} app_t;

static app_t app;

/* ------------------------------------------------------------------ */
/* Small helpers                                                       */
/* ------------------------------------------------------------------ */

/* Appends src to dst (dst has room for LCD_COLS + 1 chars). */
static void str_append(char *dst, const char *src)
{
    uint32_t n = 0u;
    while (dst[n] != '\0') n++;
    while (*src != '\0' && n < LCD_COLS) dst[n++] = *src++;
    dst[n] = '\0';
}

static int time_reached(uint32_t now, uint32_t t)
{
    return (int32_t)(now - t) >= 0;
}

/* Sleeps until the next interrupt, unless a Timer0 tick is already
 * waiting. Interrupts are masked around the check so a tick that arrives
 * just before WFI still wakes the CPU (it stays pending until enabled). */
static void sleep_until_interrupt(void)
{
    __disable_irq();
    if (!timer0_tick_pending()) {
        __WFI();
    }
    __enable_irq();
}

/* Waits for the next 20 ms Timer0 tick (low power while waiting). */
static void wait_tick(void)
{
    while (!timer0_take_tick()) {
        sleep_until_interrupt();
    }
}

static void wait_ms_ticks(uint32_t ms)
{
    uint32_t end = millis() + ms;
    while (!time_reached(millis(), end)) {
        wait_tick();
    }
}

static void beep(uint32_t ms)
{
    app.beep_until_ms = millis() + ms;
}

/* ------------------------------------------------------------------ */
/* Feedback: LCD, LEDs, relays, buzzer                                 */
/* ------------------------------------------------------------------ */

static void lcd_show_status(void)
{
    char line[LCD_COLS + 1u];

    if (app.emergency) {
        lcd_print_line(0u, "** EMERGENCY **");
        lcd_print_line(1u, "Press btn:cancel");
        return;
    }
    if (app.sensor_fault) {
        lcd_print_line(0u, "Sensor error");
        lcd_print_line(1u, "Check MPU-6050");
        return;
    }

    /* Row 0: detected gesture, or the lock state */
    if (!app.control_enabled) {
        lcd_print_line(0u, "Control: LOCKED");
    } else {
        lcd_print_line(0u, gesture_name(app.last_gesture));
    }

    /* Row 1: "Lgt:ON  Fan:OFF" */
    line[0] = '\0';
    str_append(line, "Lgt:");
    str_append(line, app.light_on ? "ON " : "OFF");
    str_append(line, "  Fan:");
    str_append(line, app.fan_on ? "ON" : "OFF");
    lcd_print_line(1u, line);
}

static uint8_t status_led_mask(void)
{
    uint8_t m = 0u;

    if (app.light_on)          m |= (uint8_t)(1u << LED_LIGHT);
    if (app.fan_on)            m |= (uint8_t)(1u << LED_FAN);
    if (app.control_enabled)   m |= (uint8_t)(1u << LED_CONTROL);
    if (gesture_is_ready())    m |= (uint8_t)(1u << LED_READY);

    switch (app.last_gesture) {
    case GESTURE_TILT_RIGHT:    m |= (uint8_t)(1u << LED_G_RIGHT);    break;
    case GESTURE_TILT_LEFT:     m |= (uint8_t)(1u << LED_G_LEFT);     break;
    case GESTURE_TILT_FORWARD:  m |= (uint8_t)(1u << LED_G_FORWARD);  break;
    case GESTURE_TILT_BACKWARD: m |= (uint8_t)(1u << LED_G_BACKWARD); break;
    default: break;
    }
    return m;
}

static void update_outputs(void)
{
    uint32_t now = millis();

    relay_set(RELAY_LIGHT, app.light_on);
    relay_set(RELAY_FAN,   app.fan_on);

    if (app.emergency) {
        /* Continuous buzzer, all LEDs blinking */
        buzzer_set(1);
        if (time_reached(now, app.blink_next_ms)) {
            app.blink_on      = (uint8_t)!app.blink_on;
            app.blink_next_ms = now + EMERGENCY_BLINK_MS;
        }
        leds_write(app.blink_on ? 0xFFu : 0x00u);
    } else {
        buzzer_set(!time_reached(now, app.beep_until_ms));
        leds_write(status_led_mask());
    }
}

/* ------------------------------------------------------------------ */
/* Command handling                                                    */
/* ------------------------------------------------------------------ */

static void handle_gesture(gesture_t g)
{
    if (g == GESTURE_SHAKE) {
        if (!app.control_enabled && !EMERGENCY_WHEN_LOCKED) {
            return;
        }
        if (!app.emergency) {
            app.emergency     = 1u;
            app.last_gesture  = g;
            app.blink_on      = 1u;
            app.blink_next_ms = millis() + EMERGENCY_BLINK_MS;
            app.lcd_dirty     = 1u;
        }
        return;
    }

    /* Other gestures are ignored while locked or during an emergency. */
    if (!app.control_enabled || app.emergency) {
        return;
    }

    switch (g) {
    case GESTURE_TILT_RIGHT:    app.light_on = 1u; break;
    case GESTURE_TILT_LEFT:     app.light_on = 0u; break;
    case GESTURE_TILT_FORWARD:  app.fan_on   = 1u; break;
    case GESTURE_TILT_BACKWARD: app.fan_on   = 0u; break;
    case GESTURE_FLAT:
        app.last_gesture = g;               /* "Hand Flat:Ready", no beep */
        app.lcd_dirty    = 1u;
        return;
    default:
        return;
    }

    app.last_gesture = g;
    app.lcd_dirty    = 1u;
    beep(BEEP_MS);                          /* confirmation beep */
}

static void handle_button(void)
{
    if (app.emergency) {
        app.emergency    = 0u;              /* cancel the alert */
        app.last_gesture = GESTURE_NONE;
    } else {
        app.control_enabled = (uint8_t)!app.control_enabled;
    }
    app.lcd_dirty = 1u;
    beep(BEEP_MS);
}

/* ------------------------------------------------------------------ */
/* Start-up: sensor detection and calibration                          */
/* ------------------------------------------------------------------ */

static void sensor_start(void)
{
    uint8_t blink = 0u;

    while (mpu6050_init() != 0) {
        lcd_print_line(0u, "MPU6050 missing");
        lcd_print_line(1u, "Check SDA/SCL");
        blink = (uint8_t)!blink;
        leds_write(blink ? 0x01u : 0x00u);
        wait_ms_ticks(SENSOR_RETRY_MS);
        i2c1_init(I2C1_SPEED_HZ);
    }
    leds_write(0x00u);
}

/* Hand held flat: average 2 s of samples as the neutral reference. */
static int calibrate(void)
{
    accel_raw_t s;
    uint32_t needed = CALIB_TIME_MS / SAMPLE_PERIOD_MS;
    uint32_t got = 0u, errors = 0u;

    lcd_print_line(0u, "Hold hand flat");
    lcd_print_line(1u, "Calibrating...");
    wait_ms_ticks(CALIB_SETTLE_MS);

    gesture_calib_begin();
    while (got < needed) {
        wait_tick();
        if (mpu6050_read_accel(&s) == 0) {
            gesture_calib_add(&s);
            got++;
        } else if (++errors > 10u) {
            return -1;
        }
    }
    return gesture_calib_end();
}

static void hardware_init(void)
{
    SystemCoreClockUpdate();        /* SystemCoreClock = 100 MHz */

    delay_init();
    leds_init();
    relay_init();                   /* both relays OFF */
    buzzer_init();
    lcd_init();
    i2c1_init(I2C1_SPEED_HZ);
    timer0_init(SAMPLE_PERIOD_MS);
    button_init();
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

int main(void)
{
    accel_raw_t sample;
    gesture_t   g;
    uint32_t    fail_count = 0u;
    uint32_t    retry_at   = 0u;

    hardware_init();

    lcd_print_line(0u, "Gesture Assist");
    lcd_print_line(1u, "Starting...");
    wait_ms_ticks(1000u);

    sensor_start();

    gesture_init();
    while (calibrate() != 0) {
        lcd_print_line(0u, "Calib failed");
        lcd_print_line(1u, "Keep hand still");
        wait_ms_ticks(1500u);
    }

    app.light_on        = 0u;
    app.fan_on          = 0u;
    app.control_enabled = 1u;
    app.emergency       = 0u;
    app.sensor_fault    = 0u;
    app.last_gesture    = GESTURE_NONE;
    app.lcd_dirty       = 1u;
    beep(2u * BEEP_MS);                     /* ready */

    for (;;) {
        /* Push button (EINT2) */
        button_poll();
        if (button_take_press()) {
            handle_button();
        }

        /* Every 20 ms: read the sensor and run gesture recognition */
        if (timer0_take_tick()) {
            if (!app.sensor_fault) {
                if (mpu6050_read_accel(&sample) == 0) {
                    fail_count = 0u;
                    g = gesture_update(&sample);
                    if (g != GESTURE_NONE) {
                        handle_gesture(g);
                    }
                } else if (++fail_count >= 5u) {
                    app.sensor_fault = 1u;  /* e.g. a loose wire */
                    app.lcd_dirty    = 1u;
                    retry_at         = millis();
                }
            } else if (time_reached(millis(), retry_at)) {
                retry_at = millis() + SENSOR_RETRY_MS;
                i2c1_init(I2C1_SPEED_HZ);
                if (mpu6050_init() == 0) {
                    app.sensor_fault = 0u;
                    fail_count       = 0u;
                    app.lcd_dirty    = 1u;
                }
            }
        }

        update_outputs();

        if (app.lcd_dirty) {
            app.lcd_dirty = 0u;
            lcd_show_status();
        }

        sleep_until_interrupt();            /* Timer0 or the button wakes us */
    }
}
