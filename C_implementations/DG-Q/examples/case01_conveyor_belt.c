/**
 * @file case01_conveyor_belt.c
 * @brief Conveyor Belt Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #1
 */

#include "case01_conveyor_belt.h"
#include "../common/plc_utils.h"

void case01_conveyor_belt_init(ConveyorBelt_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.StartBtn = false;
    inst->In.StopBtn = false;
    inst->In.JamSensor = false;
    inst->In.EStop = true;

    inst->Out.ConveyorMotor = false;
    inst->Out.FaultLamp = false;

    inst->Param.JamTimeout = 3000;

    inst->S.State = S_IDLE;
    inst->S.T_Jam = 0;
}

void case01_conveyor_belt_cyclic(ConveyorBelt_t *inst) {
    if (!inst) return;

    /* Safety interlock: E-Stop */
    if (!inst->In.EStop) {
        inst->Out.ConveyorMotor = false;
        inst->Out.FaultLamp = false;
        inst->S.State = S_IDLE;
        inst->S.T_Jam = 0;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.ConveyorMotor = false;
            inst->Out.FaultLamp = false;
            inst->S.T_Jam = 0;

            /* Stop button */
            if (inst->In.StopBtn) {
                break;
            }

            /* Reset from fault */
            if (inst->In.StartBtn && !inst->In.JamSensor) {
                inst->Out.ConveyorMotor = true;
                inst->S.State = S_RUNNING;
                inst->S.T_Jam = 0;
            }
            break;

        case S_RUNNING:
            inst->Out.ConveyorMotor = true;
            inst->Out.FaultLamp = false;

            /* Stop button */
            if (inst->In.StopBtn) {
                inst->Out.ConveyorMotor = false;
                inst->S.State = S_IDLE;
                inst->S.T_Jam = 0;
                break;
            }

            /* Jam detection: T_Jam stores the start timestamp when jam began */
            if (inst->In.JamSensor) {
                if (inst->S.T_Jam == 0) {
                    /* Jam just detected — record start time */
                    inst->S.T_Jam = get_current_time();
                }
                if (plc_timer_expired(inst->S.T_Jam, inst->Param.JamTimeout)) {
                    inst->Out.ConveyorMotor = false;
                    inst->Out.FaultLamp = true;
                    inst->S.State = S_FAULT;
                    inst->S.T_Jam = 0;
                }
            } else {
                /* No jam — reset timer */
                inst->S.T_Jam = 0;
            }
            break;

        case S_FAULT:
            inst->Out.ConveyorMotor = false;
            inst->Out.FaultLamp = true;

            /* Reset: Start button + no jam */
            if (inst->In.StartBtn && !inst->In.JamSensor) {
                inst->Out.FaultLamp = false;
                inst->S.State = S_IDLE;
                inst->S.T_Jam = 0;
            }
            break;

        default:
            inst->Out.ConveyorMotor = false;
            inst->Out.FaultLamp = false;
            inst->S.State = S_IDLE;
            inst->S.T_Jam = 0;
            break;
    }
}
