#ifndef CASE16_OIL_SEPARATOR_H
#define CASE16_OIL_SEPARATOR_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #16: Oil Separator / Centrifuge Control
 */

/**
 * @file case16_oil_separator.h
 * @requirement mapping: Case_Requirements.md -> Section #16 Oil Separator / Centrifuge Control
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t Speed;    // Process RPM
        plc_real_t Vib;      // Vibration (mm/s)
        plc_bool_t Start;   // Start command
    } In;

    // Outputs
    struct {
        plc_real_t Freq;    // Inverter frequency (0-100%)
        plc_bool_t Valve;   // Discharge valve
    } Out;

    // Parameters
    struct {
        plc_real_t Target;      // Target RPM (e.g., 3000)
        plc_real_t VibLimit;    // Maximum allowed vibration
        plc_time_t RampDuration; // Duration to ramp to 100% (ms)
    } Param;

    // Internal State
    struct {
        plc_time_t RampTimerStart;
        plc_bool_t IsTripped;
    } S;

    cr_t cr;
} OilSeparator_t;

/**
 * @brief Cyclic execution function for the Oil Separator / Centrifuge Control
 * @param separator Pointer to the oil separator instance data
 */
void case16_oil_separator_cyclic(OilSeparator_t *separator);
void case16_oil_separator_init(OilSeparator_t *separator);

#endif // CASE16_OIL_SEPARATOR_H