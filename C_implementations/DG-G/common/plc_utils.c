/** @file plc_utils.c
 *  @brief Mockable monotonic time and reentrant PID control.
 *  @requirement mapping: Case_Requirements.md -> Section 1
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 199309L
#endif
#include "plc_utils.h"
#include <stddef.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <time.h>
#endif
static plc_time_t (*time_provider)(void);
void set_time_provider(plc_time_t (*provider)(void)) { time_provider = provider; }
plc_time_t get_current_time(void) {
    if (time_provider != NULL) return time_provider();
    /* Both platform clocks are monotonic; the public TIME value wraps at 32 bits. */
#ifdef _WIN32
    return (plc_time_t)GetTickCount64();
#else
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (plc_time_t)((uint64_t)now.tv_sec * 1000u + (uint64_t)now.tv_nsec / 1000000u);
#endif
}
plc_bool_t plc_timer_expired(plc_time_t start, plc_time_t duration) {
    /* Compute elapsed time in the same unsigned width as plc_time_t. */
    return (plc_time_t)(get_current_time() - start) >= duration;
}
plc_real_t plc_pid_compute(plc_real_t setpoint, plc_real_t process_value,
                           plc_real_t kp, plc_real_t ki, plc_real_t kd,
                           plc_real_t *integral, plc_real_t *prev_error,
                           plc_bool_t *first_call, plc_real_t sample_time,
                           plc_real_t output_min, plc_real_t output_max) {
    if (!integral || !prev_error || !first_call) return output_min;
    plc_real_t error = setpoint - process_value;
    /* There is no prior error for the first derivative sample. */
    plc_real_t derivative = (!*first_call && sample_time > 0.0f)
        ? kd * (error - *prev_error) / sample_time : 0.0f;
    plc_real_t delta = sample_time > 0.0f ? error * sample_time : 0.0f;
    plc_real_t candidate = *integral + delta;
    plc_real_t output = kp * error + ki * candidate + derivative;
    /* Freeze the stored integral when the candidate would drive saturation further. */
    if (!((output > output_max && delta > 0.0f) ||
          (output < output_min && delta < 0.0f))) *integral = candidate;
    *prev_error = error;
    *first_call = false;
    if (output < output_min) return output_min;
    if (output > output_max) return output_max;
    return output;
}
