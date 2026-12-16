#ifndef CASE17_HIGH_SPEED_COUNTER_H
#define CASE17_HIGH_SPEED_COUNTER_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #17: High-Speed Counter Application
 */

/**
 * @file case17_high_speed_counter.h
 * @requirement mapping: Case_Requirements.md -> Section #17 High-Speed Counter Application
 */
typedef struct {
    // Inputs
    struct {
        plc_int_t Pulses;   // Raw pulse count (from HSC hardware)
        plc_bool_t Reset;   // Reset button
    } In;

    // Outputs
    struct {
        plc_real_t Length;  // Calculated length (mm)
        plc_bool_t Stopper; // Stopper actuator
    } Out;

    // Parameters
    struct {
        plc_real_t Scale;   // mm per pulse
        plc_real_t Target;  // Target length (mm)
    } Param;

    cr_t cr;
} HighSpeedCounter_t;

/**
 * @brief Cyclic execution function for the High-Speed Counter Application
 * @param hsc Pointer to the high-speed counter instance data
 */
void case17_high_speed_counter_cyclic(HighSpeedCounter_t *hsc);
void case17_high_speed_counter_init(HighSpeedCounter_t *hsc);

#endif // CASE17_HIGH_SPEED_COUNTER_H