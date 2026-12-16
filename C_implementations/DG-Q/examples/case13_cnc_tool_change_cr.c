/**
 * @file case13_cnc_tool_change_cr.c
 * @brief CNC Machine Tool Change — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #13
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case13_cnc_tool_change.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_cnc_tool_change(cr_t *cr)
{
    CncToolChange_t *inst = (CncToolChange_t *)cr_inst(cr);

    /* Safety interlock: spindle must be unlocked */
    if (!inst->In.Unlock) {
        inst->Out.Arm = false;
        inst->Out.Grip = false;
        inst->S.State = S_IDLE;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_cnc_tool_change(cr_t *cr)
{
    CncToolChange_t *inst = (CncToolChange_t *)cr_inst(cr);

    while (true) {
        /* ── IDLE: wait for unlock ── */
        inst->S.State = S_IDLE;
        inst->Out.Arm = false;
        inst->Out.Grip = false;

        cr_wait_until(cr, inst->In.Unlock);

        /* ── MOVING_TO_GRIP ── */
        inst->S.State = S_MOVING_TO_GRIP;
        inst->Out.Arm = true;
        inst->Out.Grip = false;

        cr_wait_until(cr, inst->In.Grip);

        /* ── GRABBING ── */
        inst->S.State = S_GRABBING;
        inst->Out.Arm = true;
        inst->Out.Grip = true;

        cr_wait_until(cr, inst->In.GripConf);

        /* ── RETURNING ── */
        inst->S.State = S_RETURNING;
        inst->Out.Arm = false;
        inst->Out.Grip = true;

        cr_wait_until(cr, inst->In.Home);

        /* ── back to IDLE ── */
        inst->Out.Grip = false;
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case13_cnc_tool_change_init(CncToolChange_t *inst)
{
    if (!inst) return;

    inst->In.Home = true;
    inst->In.Grip = false;
    inst->In.Unlock = true;
    inst->In.GripConf = false;

    inst->Out.Arm = false;
    inst->Out.Grip = false;

    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_cnc_tool_change, scan_cnc_tool_change, inst);
}

void case13_cnc_tool_change_cyclic(CncToolChange_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
