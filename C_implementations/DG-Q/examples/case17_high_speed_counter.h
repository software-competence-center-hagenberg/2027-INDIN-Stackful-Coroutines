/**
 * @file case17_high_speed_counter.h
 * @brief High-Speed Counter — Pulse counting with length calculation
 * @requirement mapping: Case_Requirements.md -> Section #17
 */

#ifndef CASE17_HIGH_SPEED_COUNTER_H
#define CASE17_HIGH_SPEED_COUNTER_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for high-speed counter (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} HighSpeedCounterState_t;

/** Instance structure for Case 17: High-Speed Counter */
typedef struct {
    struct {
        plc_int_t Pulses;
        plc_bool_t Reset;
    } In;

    struct {
        plc_real_t Length;   /* mm */
        plc_bool_t Stopper;
    } Out;

    struct {
        plc_real_t Scale;    /* mm/pulse */
        plc_real_t Target;   /* mm */
    } Param;

    struct {
        HighSpeedCounterState_t State;
    } S;

    cr_t cr;  /* MUST be last */
} HighSpeedCounter_t;

/**
 * @brief Initialize the high-speed counter.
 */
void case17_high_speed_counter_init(HighSpeedCounter_t *inst);

/**
 * @brief Execute one cyclic scan of the high-speed counter.
 */
void case17_high_speed_counter_cyclic(HighSpeedCounter_t *inst);

#endif /* CASE17_HIGH_SPEED_COUNTER_H */
