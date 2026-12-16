#include <string.h>
/**
 * @file case09_packaging_machine_cr.c
 * @brief Packaging Machine Sequence — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #9 Packaging Machine Sequence
 */

#include "case09_packaging_machine.h"
#include "../common/cr.h"

static void packaging_coroutine(cr_t *cr)
{
    PackagingMachine_t *m = cr_inst(cr);

    while (true) {

    /* Clear all outputs */
    m->S.State = S_IDLE;
    m->Out.LoadAct  = false;
    m->Out.PackAct  = false;
    m->Out.SealAct  = false;
    m->Out.EjectAct = false;

    /* IDLE: wait for start */
    cr_wait_until(cr, m->In.Start);

    /* LOADING */
    m->S.State = S_LOADING;
    m->Out.LoadAct = true;

    cr_wait_until(cr, m->In.LoadSen);

    m->Out.LoadAct = false;

    /* PACKING */
    m->S.State = S_PACKING;
    m->Out.PackAct = true;

    cr_wait_until(cr, m->In.PackSen);

    m->Out.PackAct = false;

    /* SEALING (2 s timer) */
    m->S.State = S_SEALING;
    m->S.StepTimerStart = get_current_time();
    m->Out.SealAct = true;

    cr_wait_ms(cr, 2000);

    m->Out.SealAct = false;

    /* EJECTING: wait until the sealed package clears the sensor. */
    m->S.State = S_EJECTING;
    m->S.StepTimerStart = get_current_time();
    m->Out.EjectAct = true;

    cr_wait_until(cr, m->In.SealSen);

    }
}

static bool scan_case09(cr_t *cr) {
    PackagingMachine_t *inst = cr_inst(cr);
    if (!inst->In.EStop) { inst->Out.LoadAct = false; inst->Out.PackAct = false; inst->Out.SealAct = false; inst->Out.EjectAct = false; inst->S.State = S_FAULT; return false; }
    return true;
}

void case09_packaging_machine_init(PackagingMachine_t *machine)
{
    if (machine == NULL) return;
    memset(machine, 0, sizeof(*machine));

    machine->In.Start   = false;
    machine->In.LoadSen = false;
    machine->In.PackSen = false;
    machine->In.SealSen = false;
    machine->In.EStop   = true;
    machine->Out.LoadAct  = false;
    machine->Out.PackAct  = false;
    machine->Out.SealAct  = false;
    machine->Out.EjectAct = false;

    cr_setup(&machine->cr, packaging_coroutine, scan_case09, machine);
}

void case09_packaging_machine_cyclic(PackagingMachine_t *machine) {
    if (machine == NULL) return;
    cr_run_scheduler(&machine->cr, (void (*)(void *))case09_packaging_machine_cyclic);
}
