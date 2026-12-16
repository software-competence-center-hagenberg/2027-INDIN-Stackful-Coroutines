/**
 * @file case10_temperature_pid.h
 * @brief Temperature PID Control — Anti-windup PID
 * @requirement mapping: Case_Requirements.md -> Section #10
 */

#ifndef CASE10_TEMPERATURE_PID_H
#define CASE10_TEMPERATURE_PID_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for temperature PID (PID has no FSM; S_IDLE is the only state) */
typedef enum {
    S_IDLE = 0
} TemperaturePidState_t;

/** Instance structure for Case 10: Temperature PID Control */
typedef struct {
    struct {
        plc_real_t Temp;
    } In;

    struct {
        plc_real_t HeaterPWM;
    } Out;

    struct {
        plc_real_t SetPoint;
        plc_real_t Kp;
        plc_real_t Ki;
        plc_real_t Kd;
        plc_real_t MaxTemp;
    } Param;

    struct {
        TemperaturePidState_t State;
        plc_real_t Integral;
        plc_real_t PrevError;
        plc_bool_t FirstCall;
    } S;

    cr_t cr;  /* MUST be last */
} TemperaturePid_t;

/**
 * @brief Initialize the temperature PID controller.
 */
void case10_temperature_pid_init(TemperaturePid_t *inst);

/**
 * @brief Execute one cyclic scan of the temperature PID controller.
 */
void case10_temperature_pid_cyclic(TemperaturePid_t *inst);

#endif /* CASE10_TEMPERATURE_PID_H */
