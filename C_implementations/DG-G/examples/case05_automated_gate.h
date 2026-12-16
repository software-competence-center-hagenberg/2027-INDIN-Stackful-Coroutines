#ifndef CASE05_AUTOMATED_GATE_H
#define CASE05_AUTOMATED_GATE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Automated Gate Control FSM
 */

/**
 * @file case05_automated_gate.h
 * @requirement mapping: Case_Requirements.md -> Section #5 Automated Gate Control
 */
typedef enum {
    S_NORMAL,
    S_REVERSAL_DWELL
} GateState_t;

/**
 * @brief I/O and Parameter structure for Case #5: Automated Gate Control
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t VehicleSen;
        plc_bool_t PhotoCell; // TRUE = Clear, FALSE = Blocked
        plc_bool_t OpenBtn;
        plc_bool_t CloseBtn;
        plc_bool_t LimitOpen;
        plc_bool_t LimitClose;
    } In;

    // Outputs
    struct {
        plc_bool_t MotorOpen;
        plc_bool_t MotorClose;
    } Out;

    // Parameters
    struct {
        plc_time_t TReversal; // Dwell before reverse (ms)
    } Param;

    // Internal State
    struct {
        GateState_t State;
        plc_time_t MotorDwellStart;
    } S;

    cr_t cr;
} AutomatedGate_t;

/**
 * @brief Cyclic execution function for the Automated Gate Control
 * @param gate Pointer to the gate control instance data
 */
void case05_automated_gate_cyclic(AutomatedGate_t *gate);
void case05_automated_gate_init(AutomatedGate_t *gate);

#endif // CASE05_AUTOMATED_GATE_H