/*
 * test_gesture.c - Runs the gesture recogniser on a PC with simulated
 * MPU-6050 samples. No board needed.
 *
 *   make test
 * or
 *   gcc -std=c99 -Wall -Iinc test/test_gesture.c src/gesture.c -lm -o test_gesture
 *   ./test_gesture
 */
#include <math.h>
#include <stdio.h>
#include "config.h"
#include "gesture.h"

#define DEG_TO_RAD 0.0174532925f

static int g_failures = 0;
static int g_checks   = 0;

#define CHECK(cond, msg)                                                    \
    do {                                                                    \
        g_checks++;                                                         \
        if (!(cond)) { g_failures++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
    } while (0)

/* Sample for a hand rolled by roll_deg (right = +) and pitched by
 * pitch_deg (forward = +), scaled by g_total (1.0 = still hand).     */
static accel_raw_t make_sample(float roll_deg, float pitch_deg, float g_total)
{
    accel_raw_t s;
    float r = roll_deg * DEG_TO_RAD;
    float p = pitch_deg * DEG_TO_RAD;
    float ax = -sinf(p);
    float ay = cosf(p) * sinf(r);
    float az = cosf(p) * cosf(r);
    s.x = (int16_t)lroundf(ax * g_total * ACCEL_LSB_PER_G);
    s.y = (int16_t)lroundf(ay * g_total * ACCEL_LSB_PER_G);
    s.z = (int16_t)lroundf(az * g_total * ACCEL_LSB_PER_G);
    return s;
}

/* Feeds the same pose for duration_ms. Returns the first event (or NONE)
 * and stores how many events of any kind occurred.                    */
static gesture_t hold_pose(float roll, float pitch, uint32_t duration_ms, int *events)
{
    gesture_t first = GESTURE_NONE;
    uint32_t t;
    int n = 0;
    accel_raw_t s = make_sample(roll, pitch, 1.0f);

    for (t = 0; t < duration_ms; t += SAMPLE_PERIOD_MS) {
        gesture_t g = gesture_update(&s);
        if (g != GESTURE_NONE) {
            if (first == GESTURE_NONE) first = g;
            n++;
        }
    }
    if (events) *events = n;
    return first;
}

/* Produces `peaks` spikes of 2.6 g, one every period_ms. */
static gesture_t shake(int peaks, uint32_t period_ms)
{
    gesture_t result = GESTURE_NONE;
    int i;
    uint32_t t;
    accel_raw_t spike = make_sample(0.0f, 0.0f, 2.6f);
    accel_raw_t calm  = make_sample(0.0f, 0.0f, 1.0f);

    for (i = 0; i < peaks; i++) {
        gesture_t g = gesture_update(&spike);
        if (g == GESTURE_SHAKE) result = g;
        for (t = SAMPLE_PERIOD_MS; t < period_ms; t += SAMPLE_PERIOD_MS) {
            g = gesture_update(&calm);
            if (g == GESTURE_SHAKE) result = g;
        }
    }
    return result;
}

static void calibrate_at(float roll, float pitch)
{
    uint32_t t;
    accel_raw_t s = make_sample(roll, pitch, 1.0f);
    gesture_init();
    gesture_calib_begin();
    for (t = 0; t < CALIB_TIME_MS; t += SAMPLE_PERIOD_MS) {
        gesture_calib_add(&s);
    }
    CHECK(gesture_calib_end() == 0, "calibration accepted");
}

int main(void)
{
    gesture_t g;
    int n;

    printf("Gesture recogniser tests\n");

    /* ---------------------------------------------------------- */
    printf("1. Calibration\n");
    {
        accel_raw_t s = make_sample(0, 0, 1.0f);
        gesture_init();
        gesture_calib_begin();
        CHECK(gesture_calib_end() != 0, "no samples is rejected");
        gesture_calib_begin();
        s.x = 0; s.y = 0; s.z = 0;                   /* free fall / dead sensor */
        gesture_calib_add(&s);
        CHECK(gesture_calib_end() != 0, "0 g reading is rejected");
    }
    calibrate_at(0, 0);

    /* ---------------------------------------------------------- */
    printf("2. Flat hand gives READY once\n");
    g = hold_pose(0, 0, 400, &n);
    CHECK(g == GESTURE_FLAT, "first flat -> GESTURE_FLAT");
    CHECK(n == 1, "only one FLAT event");
    CHECK(gesture_is_ready(), "ready after flat");

    /* ---------------------------------------------------------- */
    printf("3. Each tilt gives its command after 500 ms\n");
    g = hold_pose(60, 0, 1500, &n);
    CHECK(g == GESTURE_TILT_RIGHT, "roll +60 -> TILT_RIGHT");
    CHECK(n == 1, "held tilt fires only once");
    g = hold_pose(0, 0, 400, NULL);
    CHECK(g == GESTURE_FLAT, "back to flat -> ready");

    g = hold_pose(-60, 0, 1000, NULL);
    CHECK(g == GESTURE_TILT_LEFT, "roll -60 -> TILT_LEFT");
    hold_pose(0, 0, 400, NULL);

    g = hold_pose(0, 60, 1000, NULL);
    CHECK(g == GESTURE_TILT_FORWARD, "pitch +60 -> TILT_FORWARD");
    hold_pose(0, 0, 400, NULL);

    g = hold_pose(0, -60, 1000, NULL);
    CHECK(g == GESTURE_TILT_BACKWARD, "pitch -60 -> TILT_BACKWARD");
    hold_pose(0, 0, 400, NULL);

    /* ---------------------------------------------------------- */
    printf("4. Hold time and thresholds\n");
    g = hold_pose(60, 0, 300, NULL);
    CHECK(g == GESTURE_NONE, "300 ms tilt is too short");
    hold_pose(0, 0, 400, NULL);

    g = hold_pose(30, 0, 2000, NULL);
    CHECK(g == GESTURE_NONE, "30 deg is below the 40 deg threshold");
    hold_pose(0, 0, 400, NULL);

    g = hold_pose(48, 20, 1500, NULL);
    CHECK(g == GESTURE_TILT_RIGHT, "48 deg roll with some pitch -> RIGHT");
    hold_pose(0, 0, 400, NULL);

    /* ---------------------------------------------------------- */
    printf("5. Must return to flat between gestures\n");
    g = hold_pose(60, 0, 1000, NULL);
    CHECK(g == GESTURE_TILT_RIGHT, "first right");
    hold_pose(25, 0, 400, NULL);                 /* partly back, not flat */
    g = hold_pose(-60, 0, 1500, NULL);
    CHECK(g == GESTURE_NONE, "left ignored until hand was flat");
    g = hold_pose(0, 0, 400, NULL);
    CHECK(g == GESTURE_FLAT, "flat re-arms");
    g = hold_pose(-60, 0, 1000, NULL);
    CHECK(g == GESTURE_TILT_LEFT, "left accepted after flat");
    hold_pose(0, 0, 400, NULL);

    /* ---------------------------------------------------------- */
    printf("6. Rapid shake\n");
    g = shake(3, 200);
    CHECK(g == GESTURE_SHAKE, "3 peaks in 600 ms -> SHAKE");
    hold_pose(0, 0, 400, NULL);

    hold_pose(0, 0, 2000, NULL);
    g = shake(2, 200);
    CHECK(g == GESTURE_NONE, "2 peaks is not a shake");
    hold_pose(0, 0, 2000, NULL);

    g = shake(3, 600);
    CHECK(g == GESTURE_NONE, "3 peaks spread over 1.2 s is not a shake");
    hold_pose(0, 0, 2000, NULL);

    {   /* Peak that never drops below 1.5 g counts only once */
        accel_raw_t hi = make_sample(0, 0, 2.6f);
        accel_raw_t mid = make_sample(0, 0, 1.8f);
        int i;
        g = GESTURE_NONE;
        for (i = 0; i < 6; i++) {
            gesture_t e = gesture_update(i % 2 ? &mid : &hi);
            if (e == GESTURE_SHAKE) g = e;
        }
        CHECK(g == GESTURE_NONE, "no re-arm below 1.5 g -> one peak only");
        hold_pose(0, 0, 2000, NULL);
    }

    g = shake(3, 200);
    CHECK(g == GESTURE_SHAKE, "shake works while hand is not flat yet too");
    hold_pose(0, 0, 400, NULL);

    /* ---------------------------------------------------------- */
    printf("7. Calibration on a hand that is not level\n");
    calibrate_at(12, -8);                        /* user's natural flat */
    g = hold_pose(12, -8, 400, NULL);
    CHECK(g == GESTURE_FLAT, "natural flat counts as flat");
    g = hold_pose(12 + 55, -8, 1000, NULL);
    CHECK(g == GESTURE_TILT_RIGHT, "55 deg past reference -> RIGHT");
    hold_pose(12, -8, 400, NULL);
    g = hold_pose(12 + 35, -8, 1500, NULL);
    CHECK(g == GESTURE_NONE, "35 deg past reference stays below threshold");

    /* ---------------------------------------------------------- */
    printf("8. Angle readout\n");
    calibrate_at(0, 0);
    hold_pose(45, 0, 400, NULL);
    CHECK(fabsf(gesture_roll_deg() - 45.0f) < 1.0f, "roll reads 45 deg");
    CHECK(fabsf(gesture_pitch_deg()) < 1.0f, "pitch reads 0 deg");
    CHECK(fabsf(gesture_magnitude_g() - 1.0f) < 0.01f, "|a| reads 1 g");

    /* ---------------------------------------------------------- */
    printf("9. Hand tremor (+/-6 deg, +/-0.15 g noise)\n");
    {
        unsigned int seed = 12345u;
        uint32_t t;
        int right = 0, other = 0;
        calibrate_at(0, 0);
        for (t = 0; t < 6000; t += SAMPLE_PERIOD_MS) {
            float base_roll = (t >= 2000 && t < 3500) ? 60.0f : 0.0f;
            float nr, np, ng;
            accel_raw_t s;
            gesture_t e;
            seed = seed * 1103515245u + 12345u; nr = (float)((seed >> 16) % 1201) / 100.0f - 6.0f;
            seed = seed * 1103515245u + 12345u; np = (float)((seed >> 16) % 1201) / 100.0f - 6.0f;
            seed = seed * 1103515245u + 12345u; ng = (float)((seed >> 16) % 301) / 1000.0f - 0.15f;
            s = make_sample(base_roll + nr, np, 1.0f + ng);
            e = gesture_update(&s);
            if (e == GESTURE_TILT_RIGHT) right++;
            else if (e != GESTURE_NONE && e != GESTURE_FLAT) other++;
        }
        CHECK(right == 1, "one TILT_RIGHT despite tremor");
        CHECK(other == 0, "no false gestures from tremor");
    }

    printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
