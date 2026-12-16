#include <string.h>
#include "case21_agv_docking.h"
#include <stddef.h>


/**
 * @file case21_agv_docking.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #21 AGV Docking Station
 */
void case21_agv_docking_init(AGVDocking_t *agv) {
    if (agv == NULL) return;
    memset(agv, 0, sizeof(*agv));
    agv->In.Approach = false;
    agv->In.Docked = false;
    agv->In.Contact = false;
    agv->Out.Clamp = false;
    agv->Out.Charge = false;
    agv->Out.SlowDown = false;
    agv->S.State = S_IDLE;
    cr_setup(&agv->cr, NULL, NULL, agv);
}

void case21_agv_docking_cyclic(AGVDocking_t *agv) {
    if (agv == NULL) return;

    // 1. Safety Override
    // If physical dock contact is lost, immediately release clamp and stop charging, reset to IDLE
    if (!agv->In.Docked && agv->S.State != S_IDLE && agv->S.State != S_APPROACH) {
        agv->Out.Clamp = false;
        agv->Out.Charge = false;
        agv->Out.SlowDown = false;
        agv->S.State = S_IDLE;
        return;
    }

    // 2. State Machine (Step Chain)
    switch (agv->S.State) {
        case S_IDLE:
            agv->Out.Clamp = false;
            agv->Out.Charge = false;
            agv->Out.SlowDown = false;

            // Transition to APPROACH if AGV is detected
            if (agv->In.Approach) {
                agv->S.State = S_APPROACH;
                agv->Out.SlowDown = true;
                agv->Out.Clamp = false;
                agv->Out.Charge = false;
            }
            break;

        case S_APPROACH:
            agv->Out.SlowDown = true;
            agv->Out.Clamp = false;
            agv->Out.Charge = false;

            // Transition to LOCKING when physical dock contact is confirmed
            if (agv->In.Docked) {
                agv->S.State = S_LOCKING;
                agv->Out.Clamp = true;
                agv->Out.SlowDown = true;
                agv->Out.Charge = false;
            }
            break;

        case S_LOCKING:
            agv->Out.Clamp = true;
            agv->Out.Charge = false;
            // Keep SlowDown active until fully docked/locked
            agv->Out.SlowDown = true;

            // Transition to CHARGING when electrical contact is confirmed
            if (agv->In.Contact) {
                agv->S.State = S_CHARGING;
                agv->Out.Charge = true;
                agv->Out.SlowDown = false;
                agv->Out.Clamp = true;
            }
            break;

        case S_CHARGING:
            agv->Out.Clamp = true;
            agv->Out.Charge = true;
            agv->Out.SlowDown = false; // No longer moving
            break;

        default:
            agv->S.State = S_IDLE;
            break;
    }
}
