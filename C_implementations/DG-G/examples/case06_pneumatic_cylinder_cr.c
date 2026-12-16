#include <string.h>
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

        /* IDLE: wait for a command */
        cyl->S.State = S_IDLE;
        cyl->Out.SolExt = false;
        cyl->Out.SolRet = false;

        cr_wait_until(cr, cyl->In.CmdExt || cyl->In.CmdRet);

        /* Execute the commanded motion */
        if (cyl->In.CmdExt) {
            cyl->S.State = S_EXTENDING;
            cyl->Out.SolExt = true;
            cyl->Out.SolRet = false;
        } else {
            cyl->S.State = S_RETRACTING;
            cyl->Out.SolExt = false;
            cyl->Out.SolRet = true;
        }

        /* Wait for limit switch or timeout */
        {
            plc_time_t start = get_current_time();
            plc_bool_t timedOut = true;

            while (true) {
                cr_wait_until(cr, true);

                if (cyl->S.State == S_EXTENDING && cyl->In.LimExt) { timedOut = false; break; }
                if (cyl->S.State == S_RETRACTING && cyl->In.LimRet) { timedOut = false; break; }
                if (plc_timer_expired(start, cyl->Param.TTimeout)) break;
            }

            if (timedOut) {
                /* FAULT: motion timeout */
                cyl->S.State = S_FAULT;
                cyl->Out.SolExt = false;
                cyl->Out.SolRet = false;

                /* Wait for commands to clear before allowing retry */
                cr_wait_until(cr, !cyl->In.CmdExt && !cyl->In.CmdRet);
            }
        }
    }
}

void case06_pneumatic_cylinder_init(PneumaticCylinder_t *cyl)
{
    if (cyl == NULL) return;
    memset(cyl, 0, sizeof(*cyl));

    cyl->In.LimRet    = false;
    cyl->In.LimMid    = false;
    cyl->In.LimExt    = false;
    cyl->In.CmdExt    = false;
    cyl->In.CmdRet    = false;
    cyl->Out.SolExt   = false;
    cyl->Out.SolRet   = false;
    cyl->Param.TTimeout = 10000;

    cr_setup(&cyl->cr, pneumatic_cylinder_coroutine, NULL, cyl);
}

void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *cyl) {
    if (cyl == NULL) return;
    cr_run_scheduler(&cyl->cr, (void (*)(void *))case06_pneumatic_cylinder_cyclic);
}
