#ifndef CASE15_ESCALATOR_CONTROL_H
#define CASE15_ESCALATOR_CONTROL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #15: Escalator Control Logic
 */

/**
 * @file case15_escalator_control.h
 * @requirement mapping: Case_Requirements.md -> Section #15 Escalator Control Logic
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Load;      // Overload detected
        plc_bool_t EStop;     // Emergency Stop (NC, TRUE=Healthy)
        plc_bool_t Dir;       // Direction switch
    } In;

    // Outputs
    struct {
        plc_bool_t Motor;     // Motor run
        plc_bool_t Brake;     // Brake release (TRUE = Release)
    } Out;

    // Internal State
    struct {
        plc_time_t BrakeDelay; // Brake-to-Motor delay accumulation
    } S;

    cr_t cr;
} EscalatorControl_t;

/**
 * @brief Cyclic execution function for the Escalator Control Logic
 * @param esc Pointer to the escalator control instance data
 */
void case15_escalator_control_cyclic(EscalatorControl_t *esc);
void case15_escalator_control_init(EscalatorControl_t *esc);

#endif // CASE15_ESCALATOR_CONTROL_H