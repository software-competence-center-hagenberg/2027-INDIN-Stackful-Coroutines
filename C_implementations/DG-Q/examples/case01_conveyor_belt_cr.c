/**
 * @file case01_conveyor_belt_cr.c
 * @brief Conveyor Belt Control — Coroutine implementation
 * @requirement mapping: Case_Requirements.md -> Section #1
 *
 * Trumpf pattern:
 *   - task:    linear PLC sequence with while(true) + cr_wait_until  (like Sequence())
 *   - _init:   creates pool + task                                    (like CoInit + CoStart)
 *   - _cyclic: scheduler coroutine, runs scan loop                    (like _CYCLIC { CoYield(co1) })
 *   - scan:    safety checks each scan                                (like _CYCLIC safety logic)
 */

#include "case01_conveyor_belt.h"
#include "../common/plc_utils.h"

/* ── Task: natural linear PLC sequence (like Sequence()) ───────────────── */

static void task_conveyor_belt(cr_t *cr)
{
    ConveyorBelt_t *inst = (ConveyorBelt_t *)cr_inst(cr);

    /* IDLE: wait for start */
    inst->S.State = S_IDLE;
    inst->Out.ConveyorMotor = false;
    inst->Out.FaultLamp = false;

    while (true) {
        /* IDLE: wait for a valid start (E-Stop healthy, no jam) */
        cr_wait_until(cr, inst->In.StartBtn && !inst->In.JamSensor && inst->In.EStop);

        /* RUNNING */
        inst->S.State = S_RUNNING;
        inst->Out.ConveyorMotor = true;
        inst->Out.FaultLamp = false;

        while (true) {
            /* Wait for stop OR jam (both are exit conditions) */
            cr_wait_until(cr, inst->In.StopBtn || inst->In.JamSensor);

            /* Stop button → back to IDLE (loop, do NOT return) */
            if (inst->In.StopBtn) {
                inst->Out.ConveyorMotor = false;
                inst->Out.FaultLamp = false;
                inst->S.State = S_IDLE;
                break;
            }

            /* Jam detected — wait for timeout or clearance */
            plc_time_t jam_start = get_current_time();
            while (inst->In.JamSensor && !plc_timer_expired(jam_start, inst->Param.JamTimeout)) {
                sp_co_yield(cr->pool);
            }

            if (!inst->In.JamSensor) {
                /* Cleared before timeout — keep running */
                continue;
            }

            /* Timeout → FAULT */
            inst->S.State = S_FAULT;
            inst->Out.ConveyorMotor = false;
            inst->Out.FaultLamp = true;

            /* Wait for reset */
            cr_wait_until(cr, !inst->In.JamSensor && inst->In.StartBtn);

            /* Reset acknowledges the fault; the next scan accepts a start. */
            inst->S.State = S_IDLE;
            inst->Out.ConveyorMotor = false;
            inst->Out.FaultLamp = false;
            break;
        }
    }
}

/* ── Safety scan: called each scan by the scheduler ────────────────────── */

static bool scan_conveyor_belt(cr_t *cr)
{
    ConveyorBelt_t *inst = (ConveyorBelt_t *)cr_inst(cr);

    /* E-Stop and Stop discard the sequence while the scheduler keeps scanning. */
    if (!inst->In.EStop || inst->In.StopBtn) {
        inst->Out.ConveyorMotor = false;
        inst->Out.FaultLamp = false;
        inst->S.State = S_IDLE;
        return false;
    }
    return true;
}

/* ── _init: create pool + task (like CoInit + CoStart) ─────────────────── */

void case01_conveyor_belt_init(ConveyorBelt_t *inst)
{
    if (!inst) return;

    inst->In.StartBtn = false;
    inst->In.StopBtn = false;
    inst->In.JamSensor = false;
    inst->In.EStop = true;

    inst->Out.ConveyorMotor = false;
    inst->Out.FaultLamp = false;

    inst->Param.JamTimeout = 3000;
    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_conveyor_belt, scan_conveyor_belt, inst);
}

/* ── _cyclic: scheduler coroutine (like _CYCLIC { CoYield(co1) }) ──────── */
/*
 * This is the scheduler coroutine body. The test harness calls:
 *   sp_co_start(inst->cr.pool, sp_co_add(inst->cr.pool, case01_cyclic_co, inst))
 *
 * where case01_cyclic_co is a wrapper that calls case01_conveyor_belt_cyclic.
 * The scheduler runs the scan loop: safety checks + advance task + test hook.
 */

void case01_conveyor_belt_cyclic(ConveyorBelt_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
