/**
 * @file case21_agv_docking_cr.c
 * @brief AGV Docking Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #21
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The "not docked" safety interlock lives in the scan callback: when the
 * AGV is not docked the task is held while scan observation continues.
 * The sequence restarts from IDLE when the docked interlock clears.
 */

#include "case21_agv_docking.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_agv_docking(cr_t *cr)
{
    AgvDocking_t *inst = (AgvDocking_t *)cr_inst(cr);

    /* Safety interlock: not docked → reset to IDLE */
    if (!inst->In.Docked) {
        inst->Out.Clamp = false;
        inst->Out.Charge = false;
        inst->Out.SlowDown = false;
        inst->S.State = S_IDLE;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_agv_docking(cr_t *cr)
{
    AgvDocking_t *inst = (AgvDocking_t *)cr_inst(cr);

    while (true) {
        /* ── IDLE: wait for approach ── */
        inst->Out.Clamp = false;
        inst->Out.Charge = false;
        inst->Out.SlowDown = false;
        inst->S.State = S_IDLE;

        cr_wait_until(cr, inst->In.Approach);

        /* ── APPROACH: slow down ── */
        inst->Out.SlowDown = true;
        inst->S.State = S_APPROACH;

        /*
         * The scan callback guarantees Docked==T while the loop runs, so
         * this wait returns immediately; it documents the transition.
         */
        cr_wait_until(cr, inst->In.Docked);

        /* ── LOCKING: clamp ── */
        inst->Out.SlowDown = false;
        inst->Out.Clamp = true;
        inst->S.State = S_LOCKING;

        cr_wait_until(cr, inst->In.Contact);

        /* ── CHARGING ── */
        inst->Out.Charge = true;
        inst->S.State = S_CHARGING;

        /* Charge until undocked (safety interlock stops the loop) */
        while (true) {
            sp_co_yield(cr->pool);
        }
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case21_agv_docking_init(AgvDocking_t *inst)
{
    if (!inst) return;

    inst->In.Approach = false;
    inst->In.Docked = false;
    inst->In.Contact = false;

    inst->Out.Clamp = false;
    inst->Out.Charge = false;
    inst->Out.SlowDown = false;

    inst->S.State = S_IDLE;
    inst->S.ApproachActive = false;

    cr_setup(&inst->cr, task_agv_docking, scan_agv_docking, inst);
}

void case21_agv_docking_cyclic(AgvDocking_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
