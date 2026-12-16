/**
 * @file case12_batch_mixing.h
 * @brief Batch Mixing Process — Sequential dosing
 * @requirement mapping: Case_Requirements.md -> Section #12
 */

#ifndef CASE12_BATCH_MIXING_H
#define CASE12_BATCH_MIXING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for batch mixing */
typedef enum {
    S_FILL1 = 0,
    S_FILL2,
    S_MIX,
    S_IDLE
} BatchMixingState_t;

/** Instance structure for Case 12: Batch Mixing Process */
typedef struct {
    struct {
        plc_bool_t Lev1;
        plc_bool_t Lev2;
    } In;

    struct {
        plc_bool_t V1;
        plc_bool_t V2;
        plc_bool_t Mixer;
    } Out;

    struct {
        plc_time_t MixTime;
    } Param;

    struct {
        BatchMixingState_t State;
        plc_time_t T_Mix;
    } S;

    cr_t cr;  /* MUST be last */
} BatchMixing_t;

/**
 * @brief Initialize the batch mixing controller.
 */
void case12_batch_mixing_init(BatchMixing_t *inst);

/**
 * @brief Execute one cyclic scan of the batch mixing controller.
 */
void case12_batch_mixing_cyclic(BatchMixing_t *inst);

#endif /* CASE12_BATCH_MIXING_H */
