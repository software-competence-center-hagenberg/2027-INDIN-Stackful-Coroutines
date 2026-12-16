#ifndef CASE14_REDUNDANT_PUMP_H
#define CASE14_REDUNDANT_PUMP_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #14: Redundant Pump Control (Duty/Standby)
 */

/**
 * @file case14_redundant_pump.h
 * @requirement mapping: Case_Requirements.md -> Section #14 Redundant Pump Control (Duty/Standby)
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t Press;      // System pressure (Bar)
        plc_bool_t P1_Fault;  // Pump 1 fault
        plc_bool_t P2_Fault;  // Pump 2 fault
    } In;

    // Outputs
    struct {
        plc_bool_t P1;        // Pump 1 run
        plc_bool_t P2;        // Pump 2 run
    } Out;

    // Parameters
    struct {
        plc_real_t Threshold; // Pressure setpoint (Bar)
    } Param;

    // Internal State
    struct {
        plc_int_t LeadPump;   // 1 = P1 Lead, 2 = P2 Lead
        plc_bool_t NeedPumpPrev; // Previous demand state for edge detection
    } S;

    cr_t cr;
} RedundantPump_t;

/**
 * @brief Cyclic execution function for the Redundant Pump Control
 * @param pump Pointer to the pump control instance data
 */
void case14_redundant_pump_cyclic(RedundantPump_t *pump);
void case14_redundant_pump_init(RedundantPump_t *pump);

#endif // CASE14_REDUNDANT_PUMP_H