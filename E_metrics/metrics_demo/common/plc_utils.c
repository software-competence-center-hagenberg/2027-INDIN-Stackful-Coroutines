#ifndef _WIN32
#ifndef _WIN64
  #define _POSIX_C_SOURCE 199309L
#endif
#endif

#include "plc_utils.h"
#include <stddef.h>

#if defined(_WIN32) || defined(_WIN64)
  #include <windows.h>
#else
  #include <time.h>
#endif

// Global pointer for time source to allow mocking in tests
static plc_time_t (*current_time_provider)(void) = NULL;

plc_time_t real_get_current_time(void) {
#if defined(_WIN32) || defined(_WIN64)
    // Windows: GetTickCount64() returns milliseconds since boot (wall-clock)
    return (plc_time_t)GetTickCount64();
#else
    // POSIX: clock_gettime(CLOCK_MONOTONIC) — monotonic wall-clock time
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (plc_time_t)(ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000ULL);
#endif
}

plc_time_t get_current_time(void) {
    if (current_time_provider != NULL) {
        return current_time_provider();
    }
    return real_get_current_time();
}

void set_time_provider(plc_time_t (*provider)(void)) {
    current_time_provider = provider;
}

/**
 * @brief Checks if a specified duration has elapsed since the start time.
 */
plc_bool_t plc_timer_expired(plc_time_t start_time, plc_time_t duration) {
    return (get_current_time() - start_time) >= duration;
}

/**
 * @brief Basic PID controller implementation with anti-windup (conditional integration)
 *        and derivative term using error rate of change.
 * @note Reentrant — all state is caller-allocated (no static locals).
 */
plc_real_t plc_pid_compute(plc_real_t setpoint, plc_real_t process_value,
                          plc_real_t kp, plc_real_t ki, plc_real_t kd,
                          plc_real_t *integral, plc_real_t *prev_error,
                          plc_bool_t *first_call, plc_real_t sample_time,
                          plc_real_t output_min, plc_real_t output_max) {

    plc_real_t error = setpoint - process_value;

    // Proportional term
    plc_real_t p_out = kp * error;

    // Derivative term: d(error)/dt * kd
    plc_real_t d_out = 0.0f;
    if (!(*first_call) && sample_time > 0.0f) {
        d_out = kd * (error - *prev_error) / sample_time;
    }
    *prev_error = error;
    *first_call = false;

    // Integral term with anti-windup (conditional integration)
    plc_real_t integral_delta = error * sample_time;
    plc_real_t new_integral = *integral + integral_delta;
    plc_real_t i_out = ki * new_integral;

    // Compute raw output before committing the integral update
    plc_real_t output = p_out + i_out + d_out;

    // Anti-windup: if output is saturated and integral is pushing further,
    // don't accumulate — leave integral at current value (integral freezing)
    if ((output >= output_max && integral_delta > 0.0f) ||
        (output <= output_min && integral_delta < 0.0f)) {
        // Saturated — don't update integral, clamp output
        if (output > output_max) output = output_max;
        else if (output < output_min) output = output_min;
    } else {
        // Not saturated — commit integral update and clamp output
        *integral = new_integral;
        if (output > output_max) output = output_max;
        else if (output < output_min) output = output_min;
    }

    return output;
}