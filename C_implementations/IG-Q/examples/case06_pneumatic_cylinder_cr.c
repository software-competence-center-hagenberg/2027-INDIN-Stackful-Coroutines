/**
 * @file case06_pneumatic_cylinder_cr.c
 * @brief Pneumatic Cylinder Control — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #6 Pneumatic Cylinder Control
 */

#include "case06_pneumatic_cylinder.h"
#include "../common/cr.h"

static void pneumatic_cylinder_coroutine(cr_t *cr)
{
    PneumaticCylinder_t *cyl = cr_inst(cr);

    while (true) {
        /* IDLE: accept one direction, then keep it until its limit or timeout. */
        cyl->S.State = S_IDLE;
        cyl->Out.SolExt = false;
        cyl->Out.SolRet = false;
        cr_wait_until(cr, cyl->In.CmdExt || cyl->In.CmdRet);
        bool extending = cyl->In.CmdExt;
        cyl->S.State = extending ? S_EXTENDING : S_RETRACTING;
        cyl->S.MoveTimerStart = get_current_time();
        cyl->Out.SolExt = extending;
        cyl->Out.SolRet = !extending;

        cr_wait_next(cr, (extending ? cyl->In.LimExt : cyl->In.LimRet) ||
                          plc_timer_expired(cyl->S.MoveTimerStart, cyl->Param.TTimeout));
        cyl->Out.SolExt = false;
        cyl->Out.SolRet = false;
        if (!(extending ? cyl->In.LimExt : cyl->In.LimRet)) {
            cyl->S.State = S_FAULT;
            cr_wait_next(cr, !cyl->In.CmdExt && !cyl->In.CmdRet);
        }
        cyl->S.State = S_IDLE;
        sp_co_yield(cr->pool);
    }
}

void case06_pneumatic_cylinder_init(PneumaticCylinder_t *cyl)
{
    if (cyl == NULL) return;

    cyl->In.LimRet    = false;
    cyl->In.LimMid    = false;
    cyl->In.LimExt    = false;
    cyl->In.CmdExt    = false;
    cyl->In.CmdRet    = false;
    cyl->Out.SolExt   = false;
    cyl->Out.SolRet   = false;
    cyl->Param.TTimeout = 10000;
    cyl->S.State = S_IDLE;
    cyl->S.MoveTimerStart = 0;

    cr_setup(&cyl->cr, pneumatic_cylinder_coroutine, cyl);
}

void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *cyl)
{
    if (cyl == NULL) return;
    if ((unsigned)cyl->S.State > S_FAULT) {
        cyl->S.State = S_IDLE;
        cyl->Out.SolExt = cyl->Out.SolRet = false;
        cr_reset(&cyl->cr);
        return;
    }
    CR_RUN(&cyl->cr);
}
