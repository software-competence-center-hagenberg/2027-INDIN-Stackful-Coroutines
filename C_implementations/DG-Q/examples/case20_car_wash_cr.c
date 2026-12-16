/**
 * @file case20_car_wash_cr.c
 * @brief Car Wash Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #20
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The curtain safety interlock lives in the scan callback: when the curtain
 * opens the loop stops and the task restarts from IDLE on the next cr_start().
 */

#include "case20_car_wash.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_car_wash(cr_t *cr)
{
    CarWash_t *inst = (CarWash_t *)cr_inst(cr);

    /* Safety interlock: curtain open → reset to IDLE */
    if (!inst->In.Curtain) {
        inst->Out.Spray = false;
        inst->Out.Dry = false;
        inst->Out.Conv = false;
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_car_wash(cr_t *cr)
{
    CarWash_t *inst = (CarWash_t *)cr_inst(cr);

    while (true) {
        /* ── IDLE: wait for vehicle ── */
        inst->Out.Spray = false;
        inst->Out.Dry = false;
        inst->Out.Conv = false;
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;

        cr_wait_until(cr, inst->In.Veh);

        /* ── ENTRY: run conveyor in ── */
        inst->Out.Conv = true;
        inst->S.State = S_ENTRY;
        inst->S.T_State = get_current_time();

        /* Vehicle assumed at position after one scan */
        sp_co_yield(cr->pool);

        /* ── WASH ── */
        inst->Out.Conv = false;
        inst->Out.Spray = true;
        inst->S.State = S_WASH;
        inst->S.T_State = get_current_time();

        cr_wait_ms(cr, inst->Param.TWash);

        /* ── DRY ── */
        inst->Out.Spray = false;
        inst->Out.Dry = true;
        inst->S.State = S_DRY;
        inst->S.T_State = get_current_time();

        cr_wait_ms(cr, inst->Param.TDry);

        /* ── EXIT: run conveyor out ── */
        inst->Out.Dry = false;
        inst->Out.Conv = true;
        inst->S.State = S_EXIT;
        inst->S.T_State = get_current_time();

        cr_wait_until(cr, !inst->In.Veh);

        /* Back to IDLE */
        inst->Out.Conv = false;
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case20_car_wash_init(CarWash_t *inst)
{
    if (!inst) return;

    inst->In.Veh = false;
    inst->In.Curtain = true;

    inst->Out.Spray = false;
    inst->Out.Dry = false;
    inst->Out.Conv = false;

    inst->Param.TWash = 5000;
    inst->Param.TDry = 3000;

    inst->S.State = S_IDLE;
    inst->S.T_State = 0;

    cr_setup(&inst->cr, task_car_wash, scan_car_wash, inst);
}

void case20_car_wash_cyclic(CarWash_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
