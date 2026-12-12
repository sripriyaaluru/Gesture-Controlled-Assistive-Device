/*
 * gesture.c - Turns accelerometer samples into gestures.
 *
 * Processing chain for every sample (every 20 ms):
 *   1. Moving average over the last 8 samples (removes hand tremor).
 *   2. Roll and pitch from the averaged vector with atan2(), measured
 *      relative to the flat-hand reference stored during calibration.
 *   3. Total acceleration |a| from the latest raw sample. It is not
 *      averaged, because averaging would flatten the shake peaks.
 *   4. Shake: count the peaks where |a| rises above 2 g (it has to drop
 *      below 1.5 g between peaks). Three peaks within 1 s = SHAKE.
 *   5. Tilt: the angle must stay beyond 40 degrees for 500 ms, and the
 *      hand must have been flat (within 15 degrees, for at least 200 ms)
 *      since the last gesture.
 *
 * This file has no hardware access, so it is unit-tested on a PC.
 */
#include <math.h>
#include "config.h"
#include "gesture.h"

#define RAD_TO_DEG  57.2957795f

/* The double-precision maths functions are used (with float wrappers)
 * so this file also compiles in strict C90 mode, e.g. Keil ARM Compiler 5
 * without "C99 Mode" ticked. The cost at 50 samples/s is negligible.   */
static float f_atan2(float y, float x) { return (float)atan2((double)y, (double)x); }
static float f_sqrt(float v)           { return (float)sqrt((double)v); }
static float f_abs(float v)            { return (v < 0.0f) ? -v : v; }

/* --- calibration (neutral reference) --- */
static int32_t  s_cal_sum_x, s_cal_sum_y, s_cal_sum_z;
static uint32_t s_cal_count;
static float    s_roll0, s_pitch0;

/* --- moving average --- */
static int16_t  s_buf_x[MOVING_AVG_LEN], s_buf_y[MOVING_AVG_LEN], s_buf_z[MOVING_AVG_LEN];
static int32_t  s_sum_x, s_sum_y, s_sum_z;
static uint32_t s_buf_idx, s_buf_count;

/* --- latest results --- */
static float    s_roll, s_pitch, s_mag;

/* --- recogniser state --- */
static uint32_t  s_now_ms;
static uint8_t   s_ready;           /* hand was flat since the last gesture */
static gesture_t s_candidate;       /* tilt currently being held            */
static uint32_t  s_hold_ms;
static uint32_t  s_flat_ms;         /* how long the hand has been flat      */
static uint8_t   s_above_peak;      /* |a| is currently above SHAKE_G       */
static uint32_t  s_peak_ms[SHAKE_PEAKS];
static uint32_t  s_peak_count;

/* ------------------------------------------------------------------ */

static void angles_from_vector(float ax, float ay, float az, float *roll, float *pitch)
{
    *roll  = f_atan2(ay, az) * RAD_TO_DEG;
    *pitch = f_atan2(-ax, f_sqrt(ay * ay + az * az)) * RAD_TO_DEG;
}

static float wrap_180(float a)
{
    while (a >= 180.0f) a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

static void filter_reset(void)
{
    uint32_t i;
    for (i = 0u; i < MOVING_AVG_LEN; i++) {
        s_buf_x[i] = 0; s_buf_y[i] = 0; s_buf_z[i] = 0;
    }
    s_sum_x = s_sum_y = s_sum_z = 0;
    s_buf_idx = 0u;
    s_buf_count = 0u;
}

static void recogniser_reset(void)
{
    uint32_t i;
    s_now_ms      = 0u;
    s_ready       = 0u;             /* wait for a flat hand first */
    s_candidate   = GESTURE_NONE;
    s_hold_ms     = 0u;
    s_flat_ms     = 0u;
    s_above_peak  = 0u;
    s_peak_count  = 0u;
    for (i = 0u; i < SHAKE_PEAKS; i++) {
        s_peak_ms[i] = 0u;
    }
}

void gesture_init(void)
{
    s_roll0 = 0.0f;
    s_pitch0 = 0.0f;
    s_roll = s_pitch = 0.0f;
    s_mag = 1.0f;
    filter_reset();
    recogniser_reset();
}

/* ------------------------------------------------------------------ */
/* Calibration                                                         */
/* ------------------------------------------------------------------ */

void gesture_calib_begin(void)
{
    s_cal_sum_x = s_cal_sum_y = s_cal_sum_z = 0;
    s_cal_count = 0u;
}

void gesture_calib_add(const accel_raw_t *s)
{
    s_cal_sum_x += s->x;
    s_cal_sum_y += s->y;
    s_cal_sum_z += s->z;
    s_cal_count++;
}

int gesture_calib_end(void)
{
    float ax, ay, az, g;

    if (s_cal_count == 0u) {
        return -1;
    }

    ax = (float)s_cal_sum_x / (float)s_cal_count;
    ay = (float)s_cal_sum_y / (float)s_cal_count;
    az = (float)s_cal_sum_z / (float)s_cal_count;

    /* A still hand only feels gravity: |a| should be close to 1 g. */
    g = f_sqrt(ax * ax + ay * ay + az * az) / ACCEL_LSB_PER_G;
    if (g < 0.8f || g > 1.2f) {
        return -2;
    }

    /* The average reading becomes the neutral reference. */
    angles_from_vector(ax, ay, az, &s_roll0, &s_pitch0);

    filter_reset();
    recogniser_reset();
    return 0;
}

/* ------------------------------------------------------------------ */
/* Recognition                                                         */
/* ------------------------------------------------------------------ */

static gesture_t classify_tilt(float roll, float pitch)
{
    float ar = f_abs(roll);
    float ap = f_abs(pitch);

    if (ar < NEUTRAL_DEG && ap < NEUTRAL_DEG) {
        return GESTURE_FLAT;
    }
    if (ar >= ap) {                         /* the larger tilt wins */
        if (roll  >  TILT_ON_DEG) return GESTURE_TILT_RIGHT;
        if (roll  < -TILT_ON_DEG) return GESTURE_TILT_LEFT;
    } else {
        if (pitch >  TILT_ON_DEG) return GESTURE_TILT_FORWARD;
        if (pitch < -TILT_ON_DEG) return GESTURE_TILT_BACKWARD;
    }
    return GESTURE_NONE;                    /* in between: no decision */
}

/* Returns 1 when this peak completes a shake. */
static int register_peak(void)
{
    uint32_t i;

    for (i = 0u; i + 1u < SHAKE_PEAKS; i++) {
        s_peak_ms[i] = s_peak_ms[i + 1u];  /* keep the newest SHAKE_PEAKS */
    }
    s_peak_ms[SHAKE_PEAKS - 1u] = s_now_ms;
    if (s_peak_count < SHAKE_PEAKS) {
        s_peak_count++;
    }

    return (s_peak_count == SHAKE_PEAKS) &&
           ((s_now_ms - s_peak_ms[0]) <= SHAKE_WINDOW_MS);
}

gesture_t gesture_update(const accel_raw_t *s)
{
    float ax, ay, az, roll, pitch, rx, ry, rz;
    gesture_t c;

    s_now_ms += SAMPLE_PERIOD_MS;

    /* 1. moving average */
    s_sum_x += (int32_t)s->x - s_buf_x[s_buf_idx];
    s_sum_y += (int32_t)s->y - s_buf_y[s_buf_idx];
    s_sum_z += (int32_t)s->z - s_buf_z[s_buf_idx];
    s_buf_x[s_buf_idx] = s->x;
    s_buf_y[s_buf_idx] = s->y;
    s_buf_z[s_buf_idx] = s->z;
    s_buf_idx = (s_buf_idx + 1u) % MOVING_AVG_LEN;
    if (s_buf_count < MOVING_AVG_LEN) {
        s_buf_count++;
    }
    ax = (float)s_sum_x / (float)s_buf_count;
    ay = (float)s_sum_y / (float)s_buf_count;
    az = (float)s_sum_z / (float)s_buf_count;

    /* 2. angles relative to the calibrated flat hand */
    angles_from_vector(ax, ay, az, &roll, &pitch);
    s_roll  = (float)MOUNT_ROLL_SIGN  * wrap_180(roll  - s_roll0);
    s_pitch = (float)MOUNT_PITCH_SIGN * (pitch - s_pitch0);

    /* 3. magnitude of the raw sample */
    rx = (float)s->x;
    ry = (float)s->y;
    rz = (float)s->z;
    s_mag = f_sqrt(rx * rx + ry * ry + rz * rz) / ACCEL_LSB_PER_G;

    /* 4. shake detection (always active, even while waiting for flat) */
    if (!s_above_peak && s_mag > SHAKE_G) {
        s_above_peak = 1u;
        s_candidate  = GESTURE_NONE;        /* a jerk cancels any tilt hold */
        s_hold_ms    = 0u;
        if (register_peak()) {
            s_peak_count = 0u;
            s_ready      = 0u;              /* return to flat afterwards    */
            return GESTURE_SHAKE;
        }
    } else if (s_above_peak && s_mag < SHAKE_REARM_G) {
        s_above_peak = 0u;
    }

    /* 5. tilt detection with hold time and return-to-neutral */
    c = classify_tilt(s_roll, s_pitch);

    if (c == GESTURE_FLAT) {
        s_candidate = GESTURE_NONE;
        s_hold_ms   = 0u;
        s_flat_ms  += SAMPLE_PERIOD_MS;
        if (!s_ready && s_flat_ms >= NEUTRAL_HOLD_MS) {
            s_ready = 1u;
            return GESTURE_FLAT;            /* ready for the next gesture   */
        }
        return GESTURE_NONE;
    }
    s_flat_ms = 0u;

    if (c == GESTURE_NONE) {
        s_candidate = GESTURE_NONE;
        s_hold_ms   = 0u;
        return GESTURE_NONE;
    }

    if (c != s_candidate) {                 /* a new tilt starts            */
        s_candidate = c;
        s_hold_ms   = 0u;
    }
    s_hold_ms += SAMPLE_PERIOD_MS;

    if (s_ready && s_hold_ms >= GESTURE_HOLD_MS) {
        s_ready = 0u;                       /* one command per tilt         */
        return c;
    }
    return GESTURE_NONE;
}

/* ------------------------------------------------------------------ */

float gesture_roll_deg(void)    { return s_roll;  }
float gesture_pitch_deg(void)   { return s_pitch; }
float gesture_magnitude_g(void) { return s_mag;   }
int   gesture_is_ready(void)    { return (int)s_ready; }

const char *gesture_name(gesture_t g)
{
    switch (g) {
    case GESTURE_TILT_RIGHT:    return "Tilt Right";
    case GESTURE_TILT_LEFT:     return "Tilt Left";
    case GESTURE_TILT_FORWARD:  return "Tilt Forward";
    case GESTURE_TILT_BACKWARD: return "Tilt Backward";
    case GESTURE_SHAKE:         return "Rapid Shake";
    case GESTURE_FLAT:          return "Hand Flat:Ready";
    case GESTURE_NONE:
    default:                    return "Ready";
    }
}
