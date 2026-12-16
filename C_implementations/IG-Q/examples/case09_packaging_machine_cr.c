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
        /* IDLE */
        m->S.State = S_IDLE;
        m->Out.LoadAct = m->Out.PackAct = false;
        m->Out.SealAct = m->Out.EjectAct = false;
        cr_wait_until(cr, m->In.Start);

        /* LOADING -> PACKING */
        m->S.State = S_LOADING;
        m->Out.LoadAct = true;
        cr_wait_next(cr, m->In.LoadSen);
        m->Out.LoadAct = false;
        m->S.State = S_PACKING;
        m->Out.PackAct = true;
        cr_wait_next(cr, m->In.PackSen);
        m->Out.PackAct = false;

        /* SEALING -> EJECTING */
        m->S.State = S_SEALING;
        m->Out.SealAct = true;
        m->S.StepTimerStart = get_current_time();
        cr_wait_ms(cr, 2000);
        m->Out.SealAct = false;
        m->S.State = S_EJECTING;
        m->Out.EjectAct = true;
        cr_wait_ms(cr, 2000);
        m->Out.EjectAct = false;
        m->S.State = S_IDLE;
        sp_co_yield(cr->pool);
    }
}

void case09_packaging_machine_init(PackagingMachine_t *machine)
{
    if (machine == NULL) return;

    machine->In.Start   = false;
    machine->In.LoadSen = false;
    machine->In.PackSen = false;
    machine->In.SealSen = false;
    machine->In.EStop   = true;
    machine->Out.LoadAct  = false;
    machine->Out.PackAct  = false;
    machine->Out.SealAct  = false;
    machine->Out.EjectAct = false;
    machine->S.State = S_IDLE;
    machine->S.StepTimerStart = 0;

    cr_setup(&machine->cr, packaging_coroutine, machine);
}

void case09_packaging_machine_cyclic(PackagingMachine_t *machine)
{
    if (machine == NULL) return;

    if ((unsigned)machine->S.State > S_FAULT) {
        machine->S.State = S_IDLE;
        machine->Out.LoadAct = machine->Out.PackAct = false;
        machine->Out.SealAct = machine->Out.EjectAct = false;
        cr_reset(&machine->cr);
        return;
    }

    /* Safety: Emergency Stop (High Priority) */
    if (!machine->In.EStop) {
        machine->S.State = S_FAULT;
        machine->Out.LoadAct  = false;
        machine->Out.PackAct  = false;
        machine->Out.SealAct  = false;
        machine->Out.EjectAct = false;
        cr_reset(&machine->cr);
        return;
    }

    if (machine->S.State == S_FAULT) {
        machine->S.State = S_IDLE;
        return;
    }

    CR_RUN(&machine->cr);
}
