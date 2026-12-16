#ifndef CASE10_TEMPERATURE_PID_H
#define CASE10_TEMPERATURE_PID_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #10: Temperature PID Control
 */

/**
 * @file case10_temperature_pid.h
 * @requirement mapping: Case_Requirements.md -> Section #10 Temperature PID Control
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t Temp; // Process temperature (C)
    } In;

    // Outputs
    struct {
        plc_real_t HeaterPWM; // PWM Output (0-100%)
    } Out;

    // Parameters
    struct {
        plc_real_t SetPoint;   // Target temperature (C)
        plc_real_t Kp;         // Proportional gain
        plc_real_t Ki;         // Integral gain
        plc_real_t Kd;         // Derivative gain
        plc_real_t MaxTemp;    // Hardware safety limit (C)
        plc_real_t SampleTime; // Cycle time in seconds (e.g., 0.1)
    } Param;

    // Internal State
    struct {
        plc_real_t Integral;   // PID integral accumulation
        plc_real_t PrevError;  // Previous error for derivative term
        plc_bool_t FirstCall;  // True on first call (cleared after)
    } S;

    cr_t cr;
} TemperaturePID_t;

/**
 * @brief Cyclic execution function for the Temperature PID Control
 * @param pid Pointer to the temperature PID control instance data
 */
void case10_temperature_pid_cyclic(TemperaturePID_t *pid);
void case10_temperature_pid_init(TemperaturePID_t *pid);

#endif // CASE10_TEMPERATURE_PID_H