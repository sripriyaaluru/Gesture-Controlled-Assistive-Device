/*
 * gesture.h - Gesture recogniser (no hardware access, so it can also be
 * tested on a PC - see test/test_gesture.c).
 *
 * Feed one accelerometer sample every SAMPLE_PERIOD_MS with
 * gesture_update(); it returns a gesture event or GESTURE_NONE.
 *
 *   Gesture            Condition                               Event
 *   Tilt hand right    roll  > +40 deg held 500 ms             GESTURE_TILT_RIGHT
 *   Tilt hand left     roll  < -40 deg held 500 ms             GESTURE_TILT_LEFT
 *   Tilt hand forward  pitch > +40 deg held 500 ms             GESTURE_TILT_FORWARD
 *   Tilt hand backward pitch < -40 deg held 500 ms             GESTURE_TILT_BACKWARD
 *   Rapid shake        |a| > 2 g, three peaks within 1 s        GESTURE_SHAKE
 *   Hand flat          roll and pitch within +/-15 deg          GESTURE_FLAT (once, when ready again)
 *
 * After a tilt gesture or a shake, the hand must return to flat (and stay
 * flat for NEUTRAL_HOLD_MS) before another tilt gesture is accepted.
 */
#ifndef GESTURE_H
#define GESTURE_H

#include <stdint.h>
#include "accel_types.h"

typedef enum {
    GESTURE_NONE = 0,
    GESTURE_TILT_RIGHT,
    GESTURE_TILT_LEFT,
    GESTURE_TILT_FORWARD,
    GESTURE_TILT_BACKWARD,
    GESTURE_SHAKE,
    GESTURE_FLAT
} gesture_t;

void        gesture_init(void);

/* Calibration: hold the hand flat, add samples for ~2 s, then finish.
 * gesture_calib_end() returns 0 if the reading looks like a still hand
 * (|a| close to 1 g), negative otherwise.                              */
void        gesture_calib_begin(void);
void        gesture_calib_add(const accel_raw_t *s);
int         gesture_calib_end(void);

gesture_t   gesture_update(const accel_raw_t *s);

float       gesture_roll_deg(void);     /* relative to the calibrated flat hand */
float       gesture_pitch_deg(void);
float       gesture_magnitude_g(void);  /* of the latest (unfiltered) sample     */
int         gesture_is_ready(void);     /* 1 = hand has returned to flat         */

const char *gesture_name(gesture_t g);  /* text for the LCD, <= 16 chars        */

#endif /* GESTURE_H */
