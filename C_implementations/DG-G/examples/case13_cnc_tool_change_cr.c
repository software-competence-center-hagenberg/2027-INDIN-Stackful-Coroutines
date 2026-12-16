#include <string.h>
/**
 * @file case13_cnc_tool_change_cr.c
 * @brief CNC Machine Tool Change — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #13 CNC Machine Tool Change
 */

#include "case13_cnc_tool_change.h"
#include "../common/cr.h"

static void cnc_coroutine(cr_t *cr)
{
    CNCToolChange_t *c = cr_inst(cr);

    while (true) {

        /* IDLE: wait for ready (unlocked + at home) */
        c->S.State = S_IDLE;
        c->Out.Arm  = false;
        c->Out.Grip = false;

        cr_wait_until(cr, c->In.Unlock && c->In.Home);

        /* MOVING_TO_GRIP: move arm to grip position */
        c->S.State = S_MOVING_TO_GRIP;
        c->Out.Arm = true;

        cr_wait_until(cr, c->In.Grip);

        /* GRABBING: close gripper */
        c->S.State = S_GRABBING;
        c->Out.Arm  = false;
        c->Out.Grip = true;

        cr_wait_until(cr, c->In.GripConf);

        /* RETURNING: move arm back to home */
        c->S.State = S_RETURNING;
        c->Out.Arm = true;

        cr_wait_until(cr, c->In.Home);
    }
}

static bool scan_case13(cr_t *cr) {
    CNCToolChange_t *inst = cr_inst(cr);
    if (!inst->In.Unlock && inst->S.State != S_IDLE) { inst->Out.Arm = false; inst->Out.Grip = false; inst->S.State = S_IDLE; return false; }
    return true;
}

void case13_cnc_tool_change_init(CNCToolChange_t *cnc)
{
    if (cnc == NULL) return;
    memset(cnc, 0, sizeof(*cnc));

    cnc->In.Home     = true;
    cnc->In.Grip     = false;
    cnc->In.Unlock   = true;
    cnc->In.GripConf = false;
    cnc->Out.Arm  = false;
    cnc->Out.Grip = false;

    cr_setup(&cnc->cr, cnc_coroutine, scan_case13, cnc);
}

void case13_cnc_tool_change_cyclic(CNCToolChange_t *cnc) {
    if (cnc == NULL) return;
    cr_run_scheduler(&cnc->cr, (void (*)(void *))case13_cnc_tool_change_cyclic);
}
