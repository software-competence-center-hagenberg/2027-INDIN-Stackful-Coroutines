#include "case09_packaging_machine.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case09_packaging_machine.c
 * @requirement mapping: Case_Requirements.md -> Section #9 Packaging Machine Sequence
 */
void case09_packaging_machine_init(PackagingMachine_t *machine) {
    if (machine == NULL) return;
    machine->In.Start = false;
    machine->In.LoadSen = false;
    machine->In.PackSen = false;
    machine->In.SealSen = false;
    machine->In.EStop = true;
    machine->Out.LoadAct = false;
    machine->Out.PackAct = false;
    machine->Out.SealAct = false;
    machine->Out.EjectAct = false;
    machine->S.State = S_IDLE;
    machine->S.StepTimerStart = 0;
}

void case09_packaging_machine_cyclic(PackagingMachine_t *machine) {
    if (machine == NULL) return;

    // 1. Safety: Emergency Stop (High Priority)
    if (!machine->In.EStop) {
        machine->Out.LoadAct = false;
        machine->Out.PackAct = false;
        machine->Out.SealAct = false;
        machine->Out.EjectAct = false;
        machine->S.State = S_FAULT;
        return;
    }

    // 2. State Machine (Step Chain)
    switch (machine->S.State) {
        case S_IDLE:
            machine->Out.LoadAct = false;
            machine->Out.PackAct = false;
            machine->Out.SealAct = false;
            machine->Out.EjectAct = false;

            if (machine->In.Start) {
                machine->S.State = S_LOADING;
                machine->Out.LoadAct = true;
                machine->Out.PackAct = false;
                machine->Out.SealAct = false;
                machine->Out.EjectAct = false;
            }
            break;

        case S_LOADING:
            machine->Out.LoadAct = true;
            machine->Out.PackAct = false;
            machine->Out.SealAct = false;
            machine->Out.EjectAct = false;

            if (machine->In.LoadSen) {
                machine->S.State = S_PACKING;
                machine->Out.LoadAct = false;
                machine->Out.PackAct = true;
                machine->Out.SealAct = false;
                machine->Out.EjectAct = false;
            }
            break;

        case S_PACKING:
            machine->Out.LoadAct = false;
            machine->Out.PackAct = true;
            machine->Out.SealAct = false;
            machine->Out.EjectAct = false;

            if (machine->In.PackSen) {
                machine->S.State = S_SEALING;
                machine->S.StepTimerStart = get_current_time();
                machine->Out.LoadAct = false;
                machine->Out.PackAct = false;
                machine->Out.SealAct = true;
                machine->Out.EjectAct = false;
            }
            break;

        case S_SEALING:
            machine->Out.LoadAct = false;
            machine->Out.PackAct = false;
            machine->Out.SealAct = true;
            machine->Out.EjectAct = false;

            // Transition after 2 seconds
            if (plc_timer_expired(machine->S.StepTimerStart, 2000)) {
                machine->S.State = S_EJECTING;
                machine->S.StepTimerStart = 0;  // Reset for eject timer
                machine->Out.LoadAct = false;
                machine->Out.PackAct = false;
                machine->Out.SealAct = false;
                machine->Out.EjectAct = true;
            }
            break;

        case S_EJECTING:
            machine->Out.LoadAct = false;
            machine->Out.PackAct = false;
            machine->Out.SealAct = false;
            machine->Out.EjectAct = true;

            // Initialize eject timer on first entry
            if (machine->S.StepTimerStart == 0) {
                plc_time_t now = get_current_time();
                machine->S.StepTimerStart = (now == 0) ? 1 : now;
            }

            // Transition back to IDLE after eject duration
            if (plc_timer_expired(machine->S.StepTimerStart, 2000)) {
                machine->S.State = S_IDLE;
                machine->S.StepTimerStart = 0;
                machine->Out.LoadAct = false;
                machine->Out.PackAct = false;
                machine->Out.SealAct = false;
                machine->Out.EjectAct = false;
            }
            break;

        case S_FAULT:
            machine->Out.LoadAct = false;
            machine->Out.PackAct = false;
            machine->Out.SealAct = false;
            machine->Out.EjectAct = false;

            // Reset fault if EStop is restored and start is released
            if (machine->In.EStop && !machine->In.Start) {
                machine->S.State = S_IDLE;
                machine->Out.LoadAct = false;
                machine->Out.PackAct = false;
                machine->Out.SealAct = false;
                machine->Out.EjectAct = false;
            }
            break;

        default:
            machine->S.State = S_IDLE;
            break;
    }
}