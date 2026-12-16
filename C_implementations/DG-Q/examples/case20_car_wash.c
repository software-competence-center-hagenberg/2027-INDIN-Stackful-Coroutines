/**
 * @file case20_car_wash.c
 * @brief Car Wash Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #20
 */

#include "case20_car_wash.h"
#include "../common/plc_utils.h"

void case20_car_wash_init(CarWash_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Veh = false;
    inst->In.Curtain = true;

    inst->Out.Spray = false;
    inst->Out.Dry = false;
    inst->Out.Conv = false;

    inst->Param.TWash = 5000;
    inst->Param.TDry = 3000;

    inst->S.State = S_IDLE;
    inst->S.T_State = 0;
}

void case20_car_wash_cyclic(CarWash_t *inst) {
    if (!inst) return;

    /* Safety interlock: curtain open */
    if (!inst->In.Curtain) {
        inst->Out.Spray = false;
        inst->Out.Dry = false;
        inst->Out.Conv = false;
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.Spray = false;
            inst->Out.Dry = false;
            inst->Out.Conv = false;

            if (inst->In.Veh) {
                inst->Out.Conv = true;
                inst->S.State = S_ENTRY;
                inst->S.T_State = get_current_time();
            }
            break;

        case S_ENTRY:
            inst->Out.Conv = true;
            inst->Out.Spray = false;
            inst->Out.Dry = false;

            /* Vehicle assumed at position after one scan */
            inst->Out.Conv = false;
            inst->Out.Spray = true;
            inst->S.State = S_WASH;
            inst->S.T_State = get_current_time();
            break;

        case S_WASH:
            inst->Out.Spray = true;
            inst->Out.Dry = false;
            inst->Out.Conv = false;

            if (plc_timer_expired(inst->S.T_State, inst->Param.TWash)) {
                inst->Out.Spray = false;
                inst->Out.Dry = true;
                inst->S.State = S_DRY;
                inst->S.T_State = get_current_time();
            }
            break;

        case S_DRY:
            inst->Out.Dry = true;
            inst->Out.Spray = false;
            inst->Out.Conv = false;

            if (plc_timer_expired(inst->S.T_State, inst->Param.TDry)) {
                inst->Out.Dry = false;
                inst->Out.Conv = true;
                inst->S.State = S_EXIT;
                inst->S.T_State = get_current_time();
            }
            break;

        case S_EXIT:
            inst->Out.Conv = true;
            inst->Out.Spray = false;
            inst->Out.Dry = false;

            if (!inst->In.Veh) {
                inst->Out.Conv = false;
                inst->S.State = S_IDLE;
                inst->S.T_State = 0;
            }
            break;

        default:
            inst->Out.Spray = false;
            inst->Out.Dry = false;
            inst->Out.Conv = false;
            inst->S.State = S_IDLE;
            inst->S.T_State = 0;
            break;
    }
}
