#ifndef CASE23_ASRS_CRANE_H
#define CASE23_ASRS_CRANE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #23: Warehouse ASRS Crane
 */

/**
 * @file case23_asrs_crane.h
 * @requirement mapping: Case_Requirements.md -> Section #23 Warehouse ASRS Crane
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t X;       // Current X position
        plc_real_t Y;       // Current Y position
        plc_real_t Z;       // Current Z position
        plc_bool_t Load;    // Load present sensor
    } In;

    // Outputs
    struct {
        plc_real_t XM;      // X-Axis motor speed
        plc_real_t YM;      // Y-Axis motor speed
        plc_real_t ZM;      // Z-Axis motor speed
        plc_bool_t Grip;     // Gripper actuator
    } Out;

    // Parameters
    struct {
        plc_real_t TargetX;  // Target X coordinate
        plc_real_t TargetY;  // Target Y coordinate
        plc_real_t TargetZ;  // Target Z coordinate
        plc_real_t Kp;      // Positional gain
    } Param;

    cr_t cr;
} ASRSCrane_t;

/**
 * @brief Cyclic execution function for the Warehouse ASRS Crane
 * @param crane Pointer to the crane instance data
 */
void case23_asrs_crane_cyclic(ASRSCrane_t *crane);
void case23_asrs_crane_init(ASRSCrane_t *crane);

#endif // CASE23_ASRS_CRANE_H