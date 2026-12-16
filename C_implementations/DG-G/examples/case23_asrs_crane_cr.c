#include <string.h>
/**
 * @file case23_asrs_crane_cr.c
 * @brief Warehouse ASRS Crane — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #23 Warehouse ASRS Crane
 */

#include "case23_asrs_crane.h"
#include "../common/cr.h"
#include <math.h>

static void move_to_target(cr_t *cr, ASRSCrane_t *c,
                           plc_real_t *current, plc_real_t target, plc_real_t epsilon,
                           plc_real_t *motor_out)
{
    while (fabsf(*current - target) > epsilon) {
        *motor_out = (target - *current) * c->Param.Kp;
        cr_wait_until(cr, true);
    }
    *motor_out = 0.0f;
}

static void crane_coroutine(cr_t *cr)
{
    ASRSCrane_t *c = cr_inst(cr);
    const plc_real_t EPSILON = 0.01f;
    while (true) {

    /* Defaults — grip off, motors off until an axis needs motion */
    c->Out.Grip = false;
    c->Out.XM   = 0.0f;
    c->Out.YM   = 0.0f;
    c->Out.ZM   = 0.0f;

    /* ── X-Axis: move to target ── */
    move_to_target(cr, c, &c->In.X, c->Param.TargetX, EPSILON, &c->Out.XM);

    /* ── Y-Axis: move to target ── */
    move_to_target(cr, c, &c->In.Y, c->Param.TargetY, EPSILON, &c->Out.YM);

    /* ── Z-Axis: move to target ── */
    move_to_target(cr, c, &c->In.Z, c->Param.TargetZ, EPSILON, &c->Out.ZM);

    /* ── All axes at target: activate gripper ── */
    c->Out.Grip = true;

    cr_wait_until(cr, true);
    }
}

void case23_asrs_crane_init(ASRSCrane_t *crane)
{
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

    cr_setup(&crane->cr, crane_coroutine, NULL, crane);
}

void case23_asrs_crane_cyclic(ASRSCrane_t *crane) {
    if (crane == NULL) return;
    cr_run_scheduler(&crane->cr, (void (*)(void *))case23_asrs_crane_cyclic);
}
