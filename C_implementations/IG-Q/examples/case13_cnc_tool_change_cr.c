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
        /* IDLE -> MOVING_TO_GRIP */
        c->S.State = S_IDLE;
        c->Out.Arm = c->Out.Grip = false;
        cr_wait_until(cr, c->In.Unlock && c->In.Home);
        c->S.State = S_MOVING_TO_GRIP;
        c->Out.Arm = true;
        cr_wait_next(cr, c->In.Grip);

        /* GRABBING -> RETURNING */
        c->S.State = S_GRABBING;
        c->Out.Arm = false;
        c->Out.Grip = true;
        cr_wait_next(cr, c->In.GripConf);
        c->S.State = S_RETURNING;
        c->Out.Arm = true;
        cr_wait_next(cr, c->In.Home);

        c->S.State = S_IDLE;
        c->Out.Arm = c->Out.Grip = false;
        sp_co_yield(cr->pool);
    }
}

void case13_cnc_tool_change_init(CNCToolChange_t *cnc)
{
    if (cnc == NULL) return;

    cnc->In.Home     = true;
    cnc->In.Grip     = false;
    cnc->In.Unlock   = true;
    cnc->In.GripConf = false;
    cnc->Out.Arm  = false;
    cnc->Out.Grip = false;
    cnc->S.State = S_IDLE;

    cr_setup(&cnc->cr, cnc_coroutine, cnc);
}

void case13_cnc_tool_change_cyclic(CNCToolChange_t *cnc)
{
    if (cnc == NULL) return;

    /* Safety Override: spindle not unlocked */
    if (!cnc->In.Unlock) {
        if (cnc->S.State != S_IDLE) cnc->S.State = S_FAULT;
        cnc->Out.Arm  = false;
        cnc->Out.Grip = false;
        cr_reset(&cnc->cr);
        return;
    }

    if (cnc->S.State == S_FAULT || (unsigned)cnc->S.State > S_FAULT) {
        cnc->S.State = S_IDLE;
        cnc->Out.Arm = cnc->Out.Grip = false;
        cr_reset(&cnc->cr);
        return;
    }

    CR_RUN(&cnc->cr);
}
