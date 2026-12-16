#ifndef CASE08_BOILER_LEVEL_H
#define CASE08_BOILER_LEVEL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #8: Boiler Water Level Management
 */

/**
 * @file case08_boiler_level.h
 * @requirement mapping: Case_Requirements.md -> Section #8 Boiler Water Level Management
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t Level; // Level in meters
    } In;

    // Outputs
    struct {
        plc_real_t PumpSpeed; // 0.0 - 100.0%
        plc_bool_t LowAlarm;
    } Out;

    // Parameters
    struct {
        plc_real_t SetPoint;   // Target water level (m)
        plc_real_t Kp;         // Proportional gain
        plc_real_t Ki;         // Integral gain
        plc_real_t Kd;         // Derivative gain
        plc_real_t CritLow;    // Critical low threshold (m)
        plc_real_t SampleTime; // Cycle time in seconds (e.g., 0.1)
    } Param;

    // Internal State
    struct {
        plc_real_t Integral;   // PID integral accumulation
        plc_real_t PrevError;  // Previous error for derivative term
        plc_bool_t FirstCall;  // True on first call (cleared after)
    } S;

    cr_t cr;
} BoilerLevel_t;

/**
 * @brief Cyclic execution function for the Boiler Water Level Management
 * @param boiler Pointer to the boiler control instance data
 */
void case08_boiler_level_cyclic(BoilerLevel_t *boiler);
void case08_boiler_level_init(BoilerLevel_t *boiler);

#endif // CASE08_BOILER_LEVEL_H