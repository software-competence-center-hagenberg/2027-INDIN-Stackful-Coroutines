/** @file plc_utils.h
 *  @brief Time and PID helpers for cyclic PLC examples.
 *  @requirement mapping: Case_Requirements.md -> Section 1
 */
#ifndef PLC_UTILS_H
#define PLC_UTILS_H
#include "plc_types.h"
/* Return milliseconds from the installed provider, or a monotonic system clock. */
plc_time_t get_current_time(void);
/* Install a deterministic clock for tests; pass NULL to restore the system clock. */
void set_time_provider(plc_time_t (*provider)(void));
/* Unsigned subtraction keeps elapsed-time checks valid across clock wraparound. */
plc_bool_t plc_timer_expired(plc_time_t start, plc_time_t duration);
/* Update caller-owned PID history and return an output clamped to the given limits.
 * sample_time is in seconds; a nonpositive value skips integration and differentiation.
 */
plc_real_t plc_pid_compute(plc_real_t setpoint, plc_real_t process_value,
                           plc_real_t kp, plc_real_t ki, plc_real_t kd,
                           plc_real_t *integral, plc_real_t *prev_error,
                           plc_bool_t *first_call, plc_real_t sample_time,
                           plc_real_t output_min, plc_real_t output_max);
#endif
