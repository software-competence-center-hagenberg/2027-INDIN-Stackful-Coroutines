/**
 * @file case15_escalator_control.h
 * @brief Escalator Control — Brake delay and motor start/stop
 * @requirement mapping: Case_Requirements.md -> Section #15
 */

#ifndef CASE15_ESCALATOR_CONTROL_H
#define CASE15_ESCALATOR_CONTROL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for escalator control (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} EscalatorControlState_t;

/** Instance structure for Case 15: Escalator Control */
typedef struct {
    struct {
        plc_bool_t Load;
        plc_bool_t EStop;
        plc_bool_t Dir;
    } In;

    struct {
        plc_bool_t Motor;
        plc_bool_t Brake;
    } Out;

    struct {
        plc_time_t BrakeDelay;  /* ms */
    } Param;

    struct {
        EscalatorControlState_t State;
        plc_time_t T_BrakeDelay;
    } S;

    cr_t cr;  /* MUST be last */
} EscalatorControl_t;

/**
 * @brief Initialize the escalator controller.
 */
void case15_escalator_control_init(EscalatorControl_t *inst);

/**
 * @brief Execute one cyclic scan of the escalator controller.
 */
void case15_escalator_control_cyclic(EscalatorControl_t *inst);

#endif /* CASE15_ESCALATOR_CONTROL_H */
