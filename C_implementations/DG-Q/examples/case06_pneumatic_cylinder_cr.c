/**
 * @file case06_pneumatic_cylinder_cr.c
 * @brief Pneumatic Cylinder Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #6
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case06_pneumatic_cylinder.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_pneumatic_cylinder(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_pneumatic_cylinder(cr_t *cr)
{
    PneumaticCylinder_t *inst = (PneumaticCylinder_t *)cr_inst(cr);

    inst->S.State = S_IDLE;
    inst->Out.SolExt = false;
    inst->Out.SolRet = false;
    inst->S.T_Move = 0;

    while (true) {
        /* IDLE: wait for a command */
        inst->S.State = S_IDLE;
        inst->Out.SolExt = false;
        inst->Out.SolRet = false;
        inst->S.T_Move = 0;

        cr_wait_until(cr, (inst->In.CmdExt && !inst->In.LimExt) ||
                       (inst->In.CmdRet && !inst->In.LimRet));

        if (inst->In.CmdExt && !inst->In.LimExt) {
            /* EXTENDING: drive until LimExt or timeout */
            inst->S.State = S_EXTENDING;
            inst->Out.SolExt = true;
            inst->Out.SolRet = false;
            inst->S.T_Move = get_current_time();

            bool timed_out;
            {
                plc_time_t move_start = get_current_time();
                while (!inst->In.LimExt && !plc_timer_expired(move_start, inst->Param.TTimeout)) {
                    sp_co_yield(cr->pool);
                }
                timed_out = !inst->In.LimExt;
            }

            inst->Out.SolExt = false;

            if (timed_out) {
                /* Timeout fault */
                inst->S.State = S_FAULT;
                inst->Out.SolRet = false;
                inst->S.T_Move = 0;
                cr_wait_until(cr, !inst->In.CmdExt && !inst->In.CmdRet);
            } else {
                /* Reached extended limit — back to IDLE */
                inst->S.State = S_IDLE;
                inst->S.T_Move = 0;
            }
        } else {
            /* RETRACTING: drive until LimRet or timeout */
            inst->S.State = S_RETRACTING;
            inst->Out.SolRet = true;
            inst->Out.SolExt = false;
            inst->S.T_Move = get_current_time();

            bool timed_out;
            {
                plc_time_t move_start = get_current_time();
                while (!inst->In.LimRet && !plc_timer_expired(move_start, inst->Param.TTimeout)) {
                    sp_co_yield(cr->pool);
                }
                timed_out = !inst->In.LimRet;
            }

            inst->Out.SolRet = false;

            if (timed_out) {
                /* Timeout fault */
                inst->S.State = S_FAULT;
                inst->Out.SolExt = false;
                inst->S.T_Move = 0;
                cr_wait_until(cr, !inst->In.CmdExt && !inst->In.CmdRet);
            } else {
                /* Reached retracted limit — back to IDLE */
                inst->S.State = S_IDLE;
                inst->S.T_Move = 0;
            }
        }
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case06_pneumatic_cylinder_init(PneumaticCylinder_t *inst)
{
    if (!inst) return;

    inst->In.LimRet = true;
    inst->In.LimMid = false;
    inst->In.LimExt = false;
    inst->In.CmdExt = false;
    inst->In.CmdRet = false;

    inst->Out.SolExt = false;
    inst->Out.SolRet = false;

    inst->Param.TTimeout = 10000;

    inst->S.State = S_IDLE;
    inst->S.T_Move = 0;

    cr_setup(&inst->cr, task_pneumatic_cylinder, scan_pneumatic_cylinder, inst);
}

void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
