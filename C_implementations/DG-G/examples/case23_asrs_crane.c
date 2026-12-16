#include <string.h>
#include "case23_asrs_crane.h"
#include <stddef.h>
#include <math.h>


/**
 * @file case23_asrs_crane.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #23 Warehouse ASRS Crane
 */
void case23_asrs_crane_init(ASRSCrane_t *crane) {
    if (crane == NULL) return;
    memset(crane, 0, sizeof(*crane));
    crane->In.X = 0.0f;
    crane->In.Y = 0.0f;
    crane->In.Z = 0.0f;
    crane->In.Load = false;
    crane->Out.XM = 0.0f;
    crane->Out.YM = 0.0f;
    crane->Out.ZM = 0.0f;
    crane->Out.Grip = false;
    crane->Param.TargetX = 0.0f;
    crane->Param.TargetY = 0.0f;
    crane->Param.TargetZ = 0.0f;
    crane->Param.Kp = 2.0f;
    cr_setup(&crane->cr, NULL, NULL, crane);
}

void case23_asrs_crane_cyclic(ASRSCrane_t *crane) {
    if (crane == NULL) return;

    // Threshold for considering a position "reached" to prevent oscillation
    const plc_real_t EPSILON = 0.01f;

    // 1. X-Axis Control
    // Move X until it reaches target
    if (fabsf(crane->In.X - crane->Param.TargetX) > EPSILON) {
        crane->Out.XM = (crane->Param.TargetX - crane->In.X) * crane->Param.Kp;
    } else {
        crane->Out.XM = 0.0f;
    }

    // 2. Y-Axis Control
    // Move Y only if X has reached its target
    if (fabsf(crane->In.X - crane->Param.TargetX) <= EPSILON) {
        if (fabsf(crane->In.Y - crane->Param.TargetY) > EPSILON) {
            crane->Out.YM = (crane->Param.TargetY - crane->In.Y) * crane->Param.Kp;
        } else {
            crane->Out.YM = 0.0f;
        }
    } else {
        crane->Out.YM = 0.0f;
    }

    // 3. Z-Axis Control
    // Move Z only if both X and Y have reached their targets
    if (fabsf(crane->In.X - crane->Param.TargetX) <= EPSILON && 
        fabsf(crane->In.Y - crane->Param.TargetY) <= EPSILON) {
        
        if (fabsf(crane->In.Z - crane->Param.TargetZ) > EPSILON) {
            crane->Out.ZM = (crane->Param.TargetZ - crane->In.Z) * crane->Param.Kp;
        } else {
            crane->Out.ZM = 0.0f;
        }
    } else {
        crane->Out.ZM = 0.0f;
    }

    // 4. Gripper Logic
    // Activate gripper if ALL axes have reached their target coordinates
    if (fabsf(crane->In.X - crane->Param.TargetX) <= EPSILON && 
        fabsf(crane->In.Y - crane->Param.TargetY) <= EPSILON && 
        fabsf(crane->In.Z - crane->Param.TargetZ) <= EPSILON) {
        crane->Out.Grip = true;
    } else {
        crane->Out.Grip = false;
    }
}
