/**
 * @file case05_automated_gate.h
 * @brief Automated Gate Control — Vehicle detection with photo-cell reversal
 * @requirement mapping: Case_Requirements.md -> Section #5
 */

#ifndef CASE05_AUTOMATED_GATE_H
#define CASE05_AUTOMATED_GATE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for automated gate (combinational — single state) */
typedef enum {
    S_IDLE = 0
} AutomatedGateState_t;

/** Instance structure for Case 05: Automated Gate */
typedef struct {
    struct {
        plc_bool_t VehicleSen;
        plc_bool_t PhotoCell;
        plc_bool_t OpenBtn;
        plc_bool_t CloseBtn;
        plc_bool_t LimitOpen;
        plc_bool_t LimitClose;
    } In;

    struct {
        plc_bool_t MotorOpen;
        plc_bool_t MotorClose;
    } Out;

    struct {
        plc_time_t TReversal;  /* Reversal dwell time (ms) */
    } Param;

    struct {
        AutomatedGateState_t State;
        plc_time_t T_MotorDwell;  /* Reversal dwell start timestamp */
    } S;

    cr_t cr;  /* MUST be last */
} AutomatedGate_t;

/**
 * @brief Initialize the automated gate controller.
 */
void case05_automated_gate_init(AutomatedGate_t *inst);

/**
 * @brief Execute one cyclic scan of the automated gate controller.
 */
void case05_automated_gate_cyclic(AutomatedGate_t *inst);

#endif /* CASE05_AUTOMATED_GATE_H */
