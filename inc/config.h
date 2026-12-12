/*
 * config.h - All pin numbers, thresholds and timings in one place.
 *
 * Gesture-Controlled Assistive Device
 * Target : LPC1768 (ARM Cortex-M3, CCLK = 100 MHz, PCLK = 25 MHz)
 * Sensor : MPU-6050 (GY-521) on I2C1
 *
 * Change values here, not in the drivers.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ------------------------------------------------------------------ */
/* Clock                                                               */
/* ------------------------------------------------------------------ */
/* Peripheral clock. The default PCLKSEL0/PCLKSEL1 setting (after
 * SystemInit) divides CCLK by 4, so PCLK = 100 MHz / 4 = 25 MHz.
 * Only expanded inside driver files that include <LPC17xx.h>.         */
#define PCLK_HZ                 (SystemCoreClock / 4u)

/* ------------------------------------------------------------------ */
/* Timing                                                              */
/* ------------------------------------------------------------------ */
#define SAMPLE_PERIOD_MS        20u     /* Timer0 interrupt -> 50 Hz sampling  */
#define GESTURE_HOLD_MS         500u    /* tilt must be held this long          */
#define CALIB_SETTLE_MS         1000u   /* time to get the hand still           */
#define CALIB_TIME_MS           2000u   /* averaging time for neutral reference */
#define BEEP_MS                 100u    /* short confirmation beep              */
#define EMERGENCY_BLINK_MS      250u    /* LED blink half-period in emergency   */
#define BUTTON_CONFIRM_MS       40u     /* button must stay low this long       */
#define BUTTON_RELEASE_MS       60u     /* button must stay high this long      */
#define SENSOR_RETRY_MS         1000u   /* re-init period after a sensor fault  */

/* ------------------------------------------------------------------ */
/* Gesture thresholds (Table 1 of the synopsis)                        */
/* ------------------------------------------------------------------ */
#define TILT_ON_DEG             40.0f   /* |roll| or |pitch| above this = tilt */
#define NEUTRAL_DEG             15.0f   /* both within +/- this = hand flat    */
#define NEUTRAL_HOLD_MS         200u    /* flat this long before re-arming, so
                                           swinging right->left through flat
                                           does not count as "returned"       */
#define SHAKE_G                 2.0f    /* |a| above this counts as a peak     */
#define SHAKE_REARM_G           1.5f    /* |a| must fall below this between peaks */
#define SHAKE_PEAKS             3u      /* peaks needed ...                    */
#define SHAKE_WINDOW_MS         1000u   /* ... within this time                */
#define MOVING_AVG_LEN          8u      /* moving-average length (samples)     */

/* Sensor mounting on the glove. If "tilt right" is detected as "tilt
 * left", change the sign of the matching axis to -1.                  */
#define MOUNT_ROLL_SIGN         (+1)
#define MOUNT_PITCH_SIGN        (+1)

/* Set to 1 if a rapid shake should raise the emergency alert even while
 * gesture control is locked with the push button.                     */
#define EMERGENCY_WHEN_LOCKED   0

/* ------------------------------------------------------------------ */
/* MPU-6050                                                            */
/* ------------------------------------------------------------------ */
#define MPU6050_ADDR            0x68u   /* AD0 pin low (GY-521 default)        */
#define ACCEL_LSB_PER_G         8192.0f /* +/-4 g full scale                   */
#define I2C1_SPEED_HZ           100000u /* standard mode, 100 kHz              */

/* ------------------------------------------------------------------ */
/* Pin map (Table 2 of the synopsis)                                   */
/* ------------------------------------------------------------------ */
/* MPU-6050 : SDA -> P0.19 (SDA1), SCL -> P0.20 (SCL1)                 */

/* 16x2 LCD, 4-bit mode, R/W tied to GND                               */
#define LCD_D4_PIN              23u     /* P0.23 .. P0.26 = D4 .. D7 */
#define LCD_RS_PIN              27u     /* P0.27 */
#define LCD_EN_PIN              28u     /* P0.28 */

/* Eight status LEDs on P0.4 .. P0.11                                  */
#define LED_FIRST_PIN           4u
#define LED_ACTIVE_LOW          0       /* 1 if an LED lights when the pin is LOW */

/* LED numbers (0 = P0.4 ... 7 = P0.11)                                */
#define LED_LIGHT               0u      /* P0.4  light is ON            */
#define LED_FAN                 1u      /* P0.5  fan is ON              */
#define LED_CONTROL             2u      /* P0.6  gesture control enabled*/
#define LED_READY               3u      /* P0.7  hand flat, ready       */
#define LED_G_RIGHT             4u      /* P0.8  last gesture: right    */
#define LED_G_LEFT              5u      /* P0.9  last gesture: left     */
#define LED_G_FORWARD           6u      /* P0.10 last gesture: forward  */
#define LED_G_BACKWARD          7u      /* P0.11 last gesture: backward */

/* Relays, buzzer and push button on port 2                            */
#define RELAY_LIGHT_PIN         2u      /* P2.2  relay IN1 -> light */
#define RELAY_FAN_PIN           4u      /* P2.4  relay IN2 -> fan   */
#define RELAY_ACTIVE_LOW        1       /* most 5 V relay modules switch ON when IN is LOW */
#define BUZZER_PIN              3u      /* P2.3  BC547 base through 1 k */
#define BUTTON_PIN              12u     /* P2.12 EINT2, falling edge    */

#endif /* CONFIG_H */
