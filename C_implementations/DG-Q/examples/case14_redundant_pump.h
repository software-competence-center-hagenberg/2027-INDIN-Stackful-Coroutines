/**
 * @file case14_redundant_pump.h
 * @brief Redundant Pump Control — Dual pump with fault switching and rotation
 * @requirement mapping: Case_Requirements.md -> Section #14
 */

#ifndef CASE14_REDUNDANT_PUMP_H
#define CASE14_REDUNDANT_PUMP_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for redundant pump (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} RedundantPumpState_t;

/** Instance structure for Case 14: Redundant Pump Control */
typedef struct {
    struct {
        plc_real_t Press;      /* Bar */
        plc_bool_t P1_Fault;
        plc_bool_t P2_Fault;
    } In;

    struct {
        plc_bool_t P1;
        plc_bool_t P2;
    } Out;

    struct {
        plc_real_t Threshold;  /* Bar */
    } Param;

    struct {
        RedundantPumpState_t State;
        plc_int_t LeadPump;    /* 1 or 2 */
        plc_bool_t PrevNeedPump;
    } S;

    cr_t cr;  /* MUST be last */
} RedundantPump_t;

/**
 * @brief Initialize the redundant pump controller.
 */
void case14_redundant_pump_init(RedundantPump_t *inst);

/**
 * @brief Execute one cyclic scan of the redundant pump controller.
 */
void case14_redundant_pump_cyclic(RedundantPump_t *inst);

#endif /* CASE14_REDUNDANT_PUMP_H */
