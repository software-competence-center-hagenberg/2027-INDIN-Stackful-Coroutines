/**
 * @file case23_asrs_crane.c
 * @brief ASRS Crane Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #23
 */

#include "case23_asrs_crane.h"
#include "../common/plc_utils.h"

/* Epsilon for float position comparison.
 * Must be large enough that a position "within 0.001" of the target (e.g.
 * 0.9995 vs 1.0) is treated as at-target, accounting for float rounding. */
#define CRANE_EPS 0.002f

static bool crane_at(plc_real_t actual, plc_real_t target) {
    plc_real_t d = actual - target;
    if (d < 0.0f) d = -d;
    return d <= CRANE_EPS;
}

void case23_asrs_crane_init(AsrsCrane_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.X = 0.0f;
    inst->In.Y = 0.0f;
    inst->In.Z = 0.0f;
    inst->In.Load = false;

    inst->Out.XM = 0.0f;
    inst->Out.YM = 0.0f;
    inst->Out.ZM = 0.0f;
    inst->Out.Grip = false;

    inst->Param.TargetX = 1.0f;
    inst->Param.TargetY = 1.0f;
    inst->Param.TargetZ = 1.0f;
    inst->Param.Kp = 1.0f;

    inst->S.State = S_IDLE;
}

void case23_asrs_crane_cyclic(AsrsCrane_t *inst) {
    if (!inst) return;

    /* No safety interlock */

    bool x_at = crane_at(inst->In.X, inst->Param.TargetX);
    bool y_at = crane_at(inst->In.Y, inst->Param.TargetY);
    bool z_at = crane_at(inst->In.Z, inst->Param.TargetZ);

    /* Sequential axis control: X first, then Y, then Z */
    if (!x_at) {
        inst->Out.XM = (inst->Param.TargetX - inst->In.X) * inst->Param.Kp;
        inst->Out.YM = 0.0f;
        inst->Out.ZM = 0.0f;
        inst->Out.Grip = false;
    } else if (!y_at) {
        inst->Out.XM = 0.0f;
        inst->Out.YM = (inst->Param.TargetY - inst->In.Y) * inst->Param.Kp;
        inst->Out.ZM = 0.0f;
        inst->Out.Grip = false;
    } else if (!z_at) {
        inst->Out.XM = 0.0f;
        inst->Out.YM = 0.0f;
        inst->Out.ZM = (inst->Param.TargetZ - inst->In.Z) * inst->Param.Kp;
        inst->Out.Grip = false;
    } else {
        /* All axes at target */
        inst->Out.XM = 0.0f;
        inst->Out.YM = 0.0f;
        inst->Out.ZM = 0.0f;
        inst->Out.Grip = true;
    }
}
