/**
 * @file case06_pneumatic_cylinder.h
 * @brief Pneumatic Cylinder Control — Extend/retract with timeout fault
 * @requirement mapping: Case_Requirements.md -> Section #6
 */

#ifndef CASE06_PNEUMATIC_CYLINDER_H
#define CASE06_PNEUMATIC_CYLINDER_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for pneumatic cylinder */
typedef enum {
    S_IDLE = 0,
    S_EXTENDING,
    S_RETRACTING,
    S_FAULT
} PneumaticCylinderState_t;

/** Instance structure for Case 06: Pneumatic Cylinder */
typedef struct {
    struct {
        plc_bool_t LimRet;
        plc_bool_t LimMid;
        plc_bool_t LimExt;
        plc_bool_t CmdExt;
        plc_bool_t CmdRet;
    } In;

    struct {
        plc_bool_t SolExt;
        plc_bool_t SolRet;
    } Out;

    struct {
        plc_time_t TTimeout;  /* Move timeout (ms) */
    } Param;

    struct {
        PneumaticCylinderState_t State;
        plc_time_t T_Move;  /* Move start timestamp */
    } S;

    cr_t cr;  /* MUST be last */
} PneumaticCylinder_t;

/**
 * @brief Initialize the pneumatic cylinder controller.
 */
void case06_pneumatic_cylinder_init(PneumaticCylinder_t *inst);

/**
 * @brief Execute one cyclic scan of the pneumatic cylinder controller.
 */
void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *inst);

#endif /* CASE06_PNEUMATIC_CYLINDER_H */
