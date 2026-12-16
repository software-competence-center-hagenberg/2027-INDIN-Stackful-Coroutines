/**
 * @file case24_robot_pick_place.c
 * @brief Robot Pick & Place — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #24
 */

#include "case24_robot_pick_place.h"
#include "../common/plc_utils.h"

/* Simplified constant positions for all joints */
#define PICK_POS  0.0f
#define PLACE_POS 1.0f

void case24_robot_pick_place_init(RobotPickPlace_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Obj = false;
    inst->In.SafetyZone = true;
    for (int i = 0; i < JOINT_COUNT; i++) {
        inst->In.Lim[i] = false;
        inst->Out.Joint[i] = 0.0f;
    }
    inst->Out.Vac = false;

    inst->S.State = S_IDLE;
    inst->S.T_State = 0;
    inst->S.PickActive = false;
    inst->S.CycleComplete = false;
}

void case24_robot_pick_place_cyclic(RobotPickPlace_t *inst) {
    if (!inst) return;

    /* Safety interlock: any limit switch tripped or safety zone not clear */
    bool lim_tripped = false;
    for (int i = 0; i < JOINT_COUNT; i++) {
        if (inst->In.Lim[i]) {
            lim_tripped = true;
            break;
        }
    }
    if (lim_tripped || !inst->In.SafetyZone) {
        /* Freeze joints at current position */
        inst->Out.Vac = false;
        inst->S.State = S_FAULT;
        inst->S.T_State = 0;
        inst->S.PickActive = false;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.Vac = false;
            for (int i = 0; i < JOINT_COUNT; i++) {
                inst->Out.Joint[i] = PICK_POS;
            }

            if (inst->In.Obj) {
                inst->Out.Vac = true;
                inst->S.State = S_PICK;
                inst->S.T_State = get_current_time();
                inst->S.PickActive = true;
            }
            break;

        case S_PICK:
            /* Move to pick position, vacuum on */
            inst->Out.Vac = true;
            for (int i = 0; i < JOINT_COUNT; i++) {
                inst->Out.Joint[i] = PICK_POS;
            }

            /*
             * Only advance to PLACE if we were already in PICK on a previous
             * scan (i.e. entered via the IDLE transition above). This keeps
             * the PICK state observable for one scan after the IDLE→PICK
             * transition, matching the coroutine reference (which yields
             * between the PICK and PLACE stages).
             */
            if (inst->S.PickActive && plc_timer_expired(inst->S.T_State, 500)) {
                /* Move to place position, vacuum off */
                inst->Out.Vac = false;
                for (int i = 0; i < JOINT_COUNT; i++) {
                    inst->Out.Joint[i] = PLACE_POS;
                }
                inst->S.State = S_PLACE;
                inst->S.T_State = 0;  /* reset for PLACE state counting */
                inst->S.PickActive = false;
            }
            break;

        case S_PLACE:
            /* The place position was observed for one scan. Return to IDLE. */
            inst->Out.Vac = false;
            for (int i = 0; i < JOINT_COUNT; i++) {
                inst->Out.Joint[i] = PICK_POS;
            }
            inst->S.State = S_IDLE;
            inst->S.T_State = 0;
            break;

        case S_FAULT:
            /* Joints frozen at current position (set by safety interlock) */
            inst->Out.Vac = false;

            /* Recovery: if all faults cleared, return to IDLE */
            {
                bool any_lim = false;
                for (int i = 0; i < JOINT_COUNT; i++) {
                    if (inst->In.Lim[i]) { any_lim = true; break; }
                }
                if (!any_lim && inst->In.SafetyZone) {
                    inst->S.State = S_IDLE;
                    inst->S.T_State = 0;
                    inst->S.PickActive = false;
                    inst->S.CycleComplete = false;
                    if (inst->In.Obj) {
                        inst->Out.Vac = true;
                        for (int i = 0; i < JOINT_COUNT; i++) {
                            inst->Out.Joint[i] = PICK_POS;
                        }
                        inst->S.State = S_PICK;
                        inst->S.T_State = get_current_time();
                        inst->S.PickActive = true;
                    }
                }
            }
            break;

        default:
            inst->Out.Vac = false;
            for (int i = 0; i < JOINT_COUNT; i++) {
                inst->Out.Joint[i] = PICK_POS;
            }
            inst->S.State = S_IDLE;
            inst->S.T_State = 0;
            break;
    }
}
