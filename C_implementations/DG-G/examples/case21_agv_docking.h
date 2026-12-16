#ifndef CASE21_AGV_DOCKING_H
#define CASE21_AGV_DOCKING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the AGV Docking Station FSM
 */

/**
 * @file case21_agv_docking.h
 * @requirement mapping: Case_Requirements.md -> Section #21 AGV Docking Station
 */
typedef enum {
    S_IDLE,
    S_APPROACH,
    S_LOCKING,
    S_CHARGING
} AGVDockingState_t;

/**
 * @brief I/O and Parameter structure for Case #21: AGV Docking Station
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Approach;   // Approach detected
        plc_bool_t Docked;     // Physical dock contact
        plc_bool_t Contact;     // Electrical contact confirmed
    } In;

    // Outputs
    struct {
        plc_bool_t Clamp;       // Clamp actuator
        plc_bool_t Charge;      // Charger relay
        plc_bool_t SlowDown;    // AGV speed command (slow down)
    } Out;

    // Internal State
    struct {
        AGVDockingState_t State;
    } S;

    cr_t cr;
} AGVDocking_t;

/**
 * @brief Cyclic execution function for the AGV Docking Station
 * @param agv Pointer to the AGV docking instance data
 */
void case21_agv_docking_cyclic(AGVDocking_t *agv);
void case21_agv_docking_init(AGVDocking_t *agv);

#endif // CASE21_AGV_DOCKING_H