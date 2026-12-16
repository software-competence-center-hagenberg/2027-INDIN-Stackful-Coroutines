#ifndef CASE12_BATCH_MIXING_H
#define CASE12_BATCH_MIXING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Batch Mixing Process FSM
 */

/**
 * @file case12_batch_mixing.h
 * @requirement mapping: Case_Requirements.md -> Section #12 Batch Mixing Process
 */
typedef enum {
    S1_FILL1,
    S2_FILL2,
    S3_MIX,
    S4_IDLE
} MixingState_t;

/**
 * @brief I/O and Parameter structure for Case #12: Batch Mixing Process
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Lev1;   // Material 1 target reached
        plc_bool_t Lev2;   // Material 2 target reached
        plc_bool_t Start;  // Start new batch cycle
    } In;

    // Outputs
    struct {
        plc_bool_t V1;     // Valve 1 control
        plc_bool_t V2;     // Valve 2 control
        plc_bool_t Mixer;  // Mixer motor control
    } Out;

    // Parameters
    struct {
        plc_time_t TMix;   // Mixing duration (ms)
    } Param;

    // Internal State
    struct {
        MixingState_t State;
        plc_time_t MixTimerStart;
    } S;

    cr_t cr;
} BatchMixing_t;

/**
 * @brief Cyclic execution function for the Batch Mixing Process
 * @param mixer Pointer to the batch mixing instance data
 */
void case12_batch_mixing_cyclic(BatchMixing_t *mixer);

/**
 * @brief Initialize Batch Mixing instance with default parameters
 * @param mixer Pointer to the batch mixing instance data
 */
void case12_batch_mixing_init(BatchMixing_t *mixer);

#endif // CASE12_BATCH_MIXING_H