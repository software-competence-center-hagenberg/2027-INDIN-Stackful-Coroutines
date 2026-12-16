/**
 * @file case03_motor_stardelta_cr.c
 * @brief Motor Star-Delta Starter — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #3
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case03_motor_stardelta.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_motor_stardelta(cr_t *cr)
{
    MotorStarDelta_t *inst = (MotorStarDelta_t *)cr_inst(cr);

    /* Safety interlock: E-Stop, Overload, or Stop button */
    if (!inst->In.EStop || inst->In.Overload || inst->In.StopBtn) {
        inst->Out.MainCont = false;
        inst->Out.StarCont = false;
        inst->Out.DeltaCont = false;
        inst->S.State = S_OFF;
        inst->S.T_Phase = 0;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_motor_stardelta(cr_t *cr)
{
    MotorStarDelta_t *inst = (MotorStarDelta_t *)cr_inst(cr);

    /* OFF: wait for start */
    inst->S.State = S_OFF;
    inst->Out.MainCont = false;
    inst->Out.StarCont = false;
    inst->Out.DeltaCont = false;
    inst->S.T_Phase = 0;

    cr_wait_until(cr, inst->In.StartBtn && inst->In.EStop && !inst->In.Overload);

    /* STAR: run star phase for TStar ms */
    inst->S.State = S_STAR;
    inst->Out.MainCont = true;
    inst->Out.StarCont = true;
    inst->Out.DeltaCont = false;
    inst->S.T_Phase = get_current_time();

    cr_wait_ms(cr, inst->Param.TStar);

    /* DWELL: transition gap for TDwell ms */
    inst->S.State = S_DWELL;
    inst->Out.MainCont = true;
    inst->Out.StarCont = false;
    inst->Out.DeltaCont = false;
    inst->S.T_Phase = get_current_time();

    cr_wait_ms(cr, inst->Param.TDwell);

    /* DELTA: run until stop/overload/E-Stop (handled by scan callback) */
    inst->S.State = S_DELTA;
    inst->Out.MainCont = true;
    inst->Out.StarCont = false;
    inst->Out.DeltaCont = true;
    inst->S.T_Phase = get_current_time();

    while (true) {
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case03_motor_stardelta_init(MotorStarDelta_t *inst)
{
    if (!inst) return;

    inst->In.StartBtn = false;
    inst->In.StopBtn = false;
    inst->In.Overload = false;
    inst->In.EStop = true;

    inst->Out.MainCont = false;
    inst->Out.StarCont = false;
    inst->Out.DeltaCont = false;

    inst->Param.TStar = 5000;
    inst->Param.TDwell = 500;

    inst->S.State = S_OFF;
    inst->S.T_Phase = 0;

    cr_setup(&inst->cr, task_motor_stardelta, scan_motor_stardelta, inst);
}

void case03_motor_stardelta_cyclic(MotorStarDelta_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
