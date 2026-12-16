/**
 * @file plc_utils.h
 * @brief Shared utility functions for PLC examples
 * @requirement mapping: Case_Requirements.md -> Section 1.3
 */

#ifndef PLC_UTILS_H
#define PLC_UTILS_H

#include "plc_types.h"

/**
 * @brief Get current system time in milliseconds.
 *
 * Supports mocking via set_time_provider() for testing.
 * The default provider returns steady-clock time.
 *
 * @return Current time in milliseconds
 */
plc_time_t get_current_time(void);

/**
 * @brief Set a custom time provider function.
 *
 * Pass NULL to restore the default (steady-clock) provider.
 * Used by tests to control time deterministically.
 *
 * @param provider Function returning current time in ms, or NULL for default
 */
void set_time_provider(plc_time_t (*provider)(void));

/**
 * @brief Check if a duration has elapsed since a start timestamp.
 *
 * @param start    Start timestamp (ms)
 * @param duration Duration to check (ms)
 * @return true if (now - start) >= duration
 */
plc_bool_t plc_timer_expired(plc_time_t start, plc_time_t duration);

/**
 * @brief Anti-windup PID controller.
 *
 * All state is caller-allocated for reentrancy and RTOS compatibility.
 * No static locals.
 *
 * @param setpoint    Target value
 * @param process_val Current process value
 * @param kp          Proportional gain
 * @param ki          Integral gain
 * @param kd          Derivative gain
 * @param integral    Pointer to caller-allocated integral accumulator
 * @param prev_error  Pointer to caller-allocated previous error
 * @param first_call  Pointer to caller-allocated first-call flag
 * @param output_min  Minimum output clamp
 * @param output_max  Maximum output clamp
 * @param dt          Time step in seconds (use 0.01 for 100ms scan)
 * @return Computed output, clamped to [output_min, output_max]
 */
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
                           plc_real_t dt);

#endif /* PLC_UTILS_H */
