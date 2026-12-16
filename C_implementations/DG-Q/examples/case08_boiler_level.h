/**
 * @file case08_boiler_level.h
 * @brief Boiler Water Level Management — PID control with safety override
 * @requirement mapping: Case_Requirements.md -> Section #8
 */

#ifndef CASE08_BOILER_LEVEL_H
#define CASE08_BOILER_LEVEL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for boiler water level (PID has no FSM; S_IDLE is the only state) */
typedef enum {
    S_IDLE = 0
} BoilerLevelState_t;

/** Instance structure for Case 08: Boiler Water Level Management */
typedef struct {
    struct {
        plc_real_t Level;
    } In;

    struct {
        plc_real_t PumpSpeed;
        plc_bool_t LowAlarm;
    } Out;

    struct {
        plc_real_t SetPoint;
        plc_real_t Kp;
        plc_real_t Ki;
        plc_real_t Kd;
        plc_real_t CritLow;
    } Param;

    struct {
        BoilerLevelState_t State;
        plc_real_t Integral;
        plc_real_t PrevError;
        plc_bool_t FirstCall;
    } S;

    cr_t cr;  /* MUST be last */
} BoilerLevel_t;

/**
 * @brief Initialize the boiler water level controller.
 */
void case08_boiler_level_init(BoilerLevel_t *inst);

/**
 * @brief Execute one cyclic scan of the boiler water level controller.
 */
void case08_boiler_level_cyclic(BoilerLevel_t *inst);

#endif /* CASE08_BOILER_LEVEL_H */
