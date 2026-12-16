/**
 * @file case09_packaging_machine.c
 * @brief Packaging Machine Sequence — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #9
 */

#include "case09_packaging_machine.h"
#include "../common/plc_utils.h"

void case09_packaging_machine_init(PackagingMachine_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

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
}

void case09_packaging_machine_cyclic(PackagingMachine_t *inst) {
    if (!inst) return;

    /* Safety interlock: E-Stop (NC) */
    if (!inst->In.EStop) {
        inst->Out.LoadAct = false;
        inst->Out.PackAct = false;
        inst->Out.SealAct = false;
        inst->Out.EjectAct = false;
        inst->S.State = S_FAULT;
        inst->S.T_Step = 0;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = false;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = false;
            inst->S.T_Step = 0;

            if (inst->In.Start) {
                inst->Out.LoadAct = true;
                inst->S.State = S_LOADING;
            }
            break;

        case S_LOADING:
            inst->Out.LoadAct = true;
            inst->Out.PackAct = false;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = false;

            if (inst->In.LoadSen) {
                inst->Out.LoadAct = false;
                inst->Out.PackAct = true;
                inst->S.State = S_PACKING;
            }
            break;

        case S_PACKING:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = true;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = false;

            if (inst->In.PackSen) {
                inst->Out.PackAct = false;
                inst->Out.SealAct = true;
                inst->S.T_Step = get_current_time();
                inst->S.State = S_SEALING;
            }
            break;

        case S_SEALING:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = false;
            inst->Out.SealAct = true;
            inst->Out.EjectAct = false;

            if (plc_timer_expired(inst->S.T_Step, inst->Param.SealTime)) {
                inst->Out.SealAct = false;
                inst->Out.EjectAct = true;
                inst->S.State = S_EJECTING;
            }
            break;

        case S_EJECTING:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = false;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = true;

            if (inst->In.SealSen) {
                inst->Out.EjectAct = false;
                inst->S.State = S_IDLE;
            }
            break;

        case S_FAULT:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = false;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = false;
            inst->S.T_Step = 0;

            /* Recovery: E-Stop released + Start pressed */
            if (inst->In.EStop && inst->In.Start) {
                inst->Out.LoadAct = true;
                inst->S.State = S_LOADING;
            }
            break;

        default:
            inst->Out.LoadAct = false;
            inst->Out.PackAct = false;
            inst->Out.SealAct = false;
            inst->Out.EjectAct = false;
            inst->S.State = S_IDLE;
            inst->S.T_Step = 0;
            break;
    }
}
