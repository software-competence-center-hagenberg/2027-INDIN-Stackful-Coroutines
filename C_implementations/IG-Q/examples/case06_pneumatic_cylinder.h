#ifndef CASE06_PNEUMATIC_CYLINDER_H
#define CASE06_PNEUMATIC_CYLINDER_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Pneumatic Cylinder Control FSM
 */

/**
 * @file case06_pneumatic_cylinder.h
 * @requirement mapping: Case_Requirements.md -> Section #6 Pneumatic Cylinder Control
 */
typedef enum {
    S_IDLE,
    S_EXTENDING,
    S_RETRACTING,
    S_FAULT
} CylinderState_t;

/**
 * @brief I/O and Parameter structure for Case #6: Pneumatic Cylinder Control
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t LimRet;  // Retracted limit switch
        plc_bool_t LimMid;   // Mid-position limit switch
        plc_bool_t LimExt;   // Extended limit switch
        plc_bool_t CmdExt;   // Command to Extend
        plc_bool_t CmdRet;   // Command to Retract
    } In;

    // Outputs
    struct {
        plc_bool_t SolExt;  // Extension Solenoid
        plc_bool_t SolRet;   // Retraction Solenoid
    } Out;

    // Parameters
    struct {
        plc_time_t TTimeout;  // Movement timeout (ms)
    } Param;

    // Internal State
    struct {
        CylinderState_t State;
        plc_time_t MoveTimerStart;
    } S;

    cr_t cr;
} PneumaticCylinder_t;

/**
 * @brief Cyclic execution function for the Pneumatic Cylinder Control
 * @param cyl Pointer to the cylinder control instance data
 */
void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *cyl);
void case06_pneumatic_cylinder_init(PneumaticCylinder_t *cyl);

#endif // CASE06_PNEUMATIC_CYLINDER_H