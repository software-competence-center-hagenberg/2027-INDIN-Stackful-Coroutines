/**
 * @file case21_agv_docking.h
 * @brief AGV Docking Control — Approach, lock, and charge sequence
 * @requirement mapping: Case_Requirements.md -> Section #21
 */

#ifndef CASE21_AGV_DOCKING_H
#define CASE21_AGV_DOCKING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for AGV docking */
typedef enum {
    S_IDLE = 0,
    S_APPROACH,
    S_LOCKING,
    S_CHARGING
} AgvDockingState_t;

/** Instance structure for Case 21: AGV Docking Control */
typedef struct {
    struct {
        plc_bool_t Approach;  /* AGV approaching */
        plc_bool_t Docked;    /* AGV docked */
        plc_bool_t Contact;   /* Electrical contact made */
    } In;

    struct {
        plc_bool_t Clamp;
        plc_bool_t Charge;
        plc_bool_t SlowDown;
    } Out;

    struct {
        AgvDockingState_t State;
        plc_bool_t ApproachActive;  /* retained for the shared instance layout */
    } S;

    cr_t cr;  /* MUST be last */
} AgvDocking_t;

/**
 * @brief Initialize the AGV docking controller.
 */
void case21_agv_docking_init(AgvDocking_t *inst);

/**
 * @brief Execute one cyclic scan of the AGV docking controller.
 */
void case21_agv_docking_cyclic(AgvDocking_t *inst);

#endif /* CASE21_AGV_DOCKING_H */
