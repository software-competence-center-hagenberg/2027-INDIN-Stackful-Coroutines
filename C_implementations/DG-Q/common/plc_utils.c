/**
 * @file plc_utils.c
 * @brief Shared utility functions for PLC examples
 * @requirement mapping: Case_Requirements.md -> Section 1.3
 */

#include "plc_utils.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif

/* ── Time provider ─────────────────────────────────────────────────────── */

static plc_time_t (*s_time_provider)(void) = NULL;

static plc_time_t default_time_provider(void) {
#ifdef _WIN32
    return (plc_time_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (plc_time_t)(ts.tv_sec * 1000u + ts.tv_nsec / 1000000u);
#endif
}

void set_time_provider(plc_time_t (*provider)(void)) {
    s_time_provider = provider;
}

plc_time_t get_current_time(void) {
    if (s_time_provider) {
        return s_time_provider();
    }
    return default_time_provider();
}

/* ── Timer ─────────────────────────────────────────────────────────────── */

plc_bool_t plc_timer_expired(plc_time_t start, plc_time_t duration) {
    plc_time_t now = get_current_time();
    return (now - start) >= duration;
}

/* ── PID Controller ────────────────────────────────────────────────────── */

plc_real_t plc_pid_compute(plc_real_t setpoint,
                           plc_real_t process_val,
                           plc_real_t kp,
                           plc_real_t ki,
                           plc_real_t kd,
                           plc_real_t *integral,
                           plc_real_t *prev_error,
                           plc_bool_t *first_call,
                           plc_real_t output_min,
                           plc_real_t output_max,
                           plc_real_t dt) {
    plc_real_t error = setpoint - process_val;

    /* Proportional */
    plc_real_t p_term = kp * error;

    /* Integral with anti-windup (clamping) */
    if (*first_call) {
        *integral = 0.0f;
        *prev_error = error;
        *first_call = false;
    }

    *integral += error * dt;

    /* Derivative */
    plc_real_t d_term = 0.0f;
    if (!*first_call) {
        d_term = kd * (error - *prev_error) / dt;
    }
    *prev_error = error;

    plc_real_t output = p_term + ki * (*integral) + d_term;

    /* Anti-windup: if output is saturated, back-calculate integral */
    if (output > output_max) {
        output = output_max;
        /* Back-calculate integral to prevent windup */
        plc_real_t max_integral = (output_max - p_term - d_term) / ki;
        if (ki > 0.0f && *integral > max_integral) {
            *integral = max_integral;
        }
    } else if (output < output_min) {
        output = output_min;
        plc_real_t min_integral = (output_min - p_term - d_term) / ki;
        if (ki > 0.0f && *integral < min_integral) {
            *integral = min_integral;
        }
    }

    return output;
}
