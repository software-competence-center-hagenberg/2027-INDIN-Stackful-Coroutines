#ifndef CASE07_SILO_WEIGHING_H
#define CASE07_SILO_WEIGHING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #7: Silo Weighing System
 */

/**
 * @file case07_silo_weighing.h
 * @requirement mapping: Case_Requirements.md -> Section #7 Silo Weighing System
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t LoadCell;    // Raw weight signal (kg)
        plc_bool_t CmdDischarge; // Discharge command
    } In;

    // Outputs
    struct {
        plc_bool_t Discharge;  // Discharge valve control
        plc_bool_t FillAlarm;   // Target reached indicator
    } Out;

    // Parameters
    struct {
        plc_real_t Tare;        // Tare offset (kg)
        plc_real_t Target;      // Target fill weight (kg)
    } Param;

    // Internal State
    struct {
        plc_real_t NetWeight;   // Calculated net weight
    } S;

    cr_t cr;
} SiloWeighing_t;

/**
 * @brief Cyclic execution function for the Silo Weighing System
 * @param silo Pointer to the silo weighing instance data
 */
void case07_silo_weighing_cyclic(SiloWeighing_t *silo);
void case07_silo_weighing_init(SiloWeighing_t *silo);

#endif // CASE07_SILO_WEIGHING_H