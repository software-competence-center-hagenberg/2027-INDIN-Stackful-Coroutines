/**
 * @file case07_silo_weighing.h
 * @brief Silo Weighing Control — Load cell monitoring with discharge control
 * @requirement mapping: Case_Requirements.md -> Section #7
 */

#ifndef CASE07_SILO_WEIGHING_H
#define CASE07_SILO_WEIGHING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for silo weighing (combinational — single state) */
typedef enum {
    S_IDLE = 0
} SiloWeighingState_t;

/** Instance structure for Case 07: Silo Weighing */
typedef struct {
    struct {
        plc_real_t LoadCell;    /* kg */
        plc_bool_t CmdDischarge;
    } In;

    struct {
        plc_bool_t Discharge;
        plc_bool_t FillAlarm;
    } Out;

    struct {
        plc_real_t Tare;    /* kg */
        plc_real_t Target;  /* kg */
    } Param;

    struct {
        SiloWeighingState_t State;
        plc_real_t NetWeight;  /* kg */
    } S;

    cr_t cr;  /* MUST be last */
} SiloWeighing_t;

/**
 * @brief Initialize the silo weighing controller.
 */
void case07_silo_weighing_init(SiloWeighing_t *inst);

/**
 * @brief Execute one cyclic scan of the silo weighing controller.
 */
void case07_silo_weighing_cyclic(SiloWeighing_t *inst);

#endif /* CASE07_SILO_WEIGHING_H */
