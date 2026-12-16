#ifndef PLC_UTILS_H
#define PLC_UTILS_H

#include "plc_types.h"

/**
 * @brief Mock function to get current system time in milliseconds.
 * In a real PLC system, this would be provided by the RTOS or Hardware Timer.
 */
plc_time_t get_current_time(void);
void set_time_provider(plc_time_t (*provider)(void));

/**
 * @brief Checks if a specified duration has elapsed since the start time.
 * @param start_time The time when the timer was started.
 * @param duration The required duration in milliseconds.
 * @return true if the duration has elapsed, false otherwise.
 */
plc_bool_t plc_timer_expired(plc_time_t start_time, plc_time_t duration);

/**
 * @brief Basic PID controller implementation with anti-windup (reentrant — no static locals).
 * @param setpoint The target value.
 * @param process_value The current measured value.
 * @param kp Proportional gain.
 * @param ki Integral gain.
 * @param kd Derivative gain.
 * @param integral Pointer to the persistent integral accumulation value.
 * @param prev_error Pointer to the previous error (caller-allocated, stored in the instance struct).
 * @param first_call Pointer to a flag: set to true before the first call; the function clears it after the first call.
 * @param sample_time The time interval between calls in seconds.
 * @param output_min Minimum allowed output (for anti-windup clamping).
 * @param output_max Maximum allowed output (for anti-windup clamping).
 * @return The computed control output (clamped to [output_min, output_max]).
 */
plc_real_t plc_pid_compute(plc_real_t setpoint, plc_real_t process_value,
                          plc_real_t kp, plc_real_t ki, plc_real_t kd,
                          plc_real_t *integral, plc_real_t *prev_error,
                          plc_bool_t *first_call, plc_real_t sample_time,
                          plc_real_t output_min, plc_real_t output_max);

#endif // PLC_UTILS_H