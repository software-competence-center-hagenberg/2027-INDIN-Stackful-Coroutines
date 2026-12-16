/**
 * @file case09_packaging_machine_cr.c
 * @brief Packaging Machine Sequence — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #9
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case09_packaging_machine.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_packaging_machine(cr_t *cr)
{
    PackagingMachine_t *inst = (PackagingMachine_t *)cr_inst(cr);

    /* Safety interlock: E-Stop (NC) */
    if (!inst->In.EStop) {
        inst->Out.LoadAct = false;
        inst->Out.PackAct = false;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = false;
        inst->S.State = S_FAULT;
        inst->S.T_Step = 0;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_packaging_machine(cr_t *cr)
{
    PackagingMachine_t *inst = (PackagingMachine_t *)cr_inst(cr);

    while (true) {
        /* IDLE: wait for start */
        inst->S.State = S_IDLE;
        inst->Out.LoadAct = false;
        inst->Out.PackAct = false;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = false;
        inst->S.T_Step = 0;

        cr_wait_until(cr, inst->In.Start);

        /* LOADING: drive load actuator until LoadSen */
        inst->S.State = S_LOADING;
        inst->Out.LoadAct = true;
        inst->Out.PackAct = false;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = false;

        cr_wait_until(cr, inst->In.LoadSen);

        /* PACKING: drive pack actuator until PackSen */
        inst->S.State = S_PACKING;
        inst->Out.LoadAct = false;
        inst->Out.PackAct = true;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = false;

        cr_wait_until(cr, inst->In.PackSen);

        /* SEALING: seal for SealTime ms */
        inst->S.State = S_SEALING;
        inst->Out.LoadAct = false;
        inst->Out.PackAct = false;
        inst->Out.SealAct = true;
        inst->Out.EjectAct = false;
        inst->S.T_Step = get_current_time();

        cr_wait_ms(cr, inst->Param.SealTime);

        /* EJECTING: eject until SealSen */
        inst->S.State = S_EJECTING;
        inst->Out.LoadAct = false;
        inst->Out.PackAct = false;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = true;

        cr_wait_until(cr, inst->In.SealSen);

        /* Back to IDLE */
        inst->Out.EjectAct = false;
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case09_packaging_machine_init(PackagingMachine_t *inst)
{
    if (!inst) return;

    inst->In.Start = false;
    inst->In.LoadSen = false;
    inst->In.PackSen = false;
    inst->In.SealSen = false;
    inst->In.EStop = true;

    inst->Out.LoadAct = false;
    inst->Out.PackAct = false;
    inst->Out.SealAct = false;
    inst->Out.EjectAct = false;

    inst->Param.SealTime = 2000;

    inst->S.State = S_IDLE;
    inst->S.T_Step = 0;

    cr_setup(&inst->cr, task_packaging_machine, scan_packaging_machine, inst);
}

void case09_packaging_machine_cyclic(PackagingMachine_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
