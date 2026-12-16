/**
 * @file case18_elevator_control.c
 * @brief Elevator Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #18
 */

#include "case18_elevator_control.h"
#include "../common/plc_utils.h"

void case18_elevator_control_init(ElevatorControl_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    for (int i = 0; i < FLOOR_COUNT; i++) {
        inst->In.Call[i] = false;
        inst->In.Floor[i] = false;
    }
    inst->In.Door = true;  /* NC: true = closed */

    inst->Out.Up = false;
    inst->Out.Down = false;
    inst->Out.DoorOpen = false;

    inst->Param.Reserved = 0.0f;

    inst->S.State = S_IDLE;
    inst->S.CurrentFloor = 0;
    inst->S.TargetFloor = 0;
}

void case18_elevator_control_cyclic(ElevatorControl_t *inst) {
    if (!inst) return;

    /* Safety interlock: Door open (NC: Door==F means open) → stop motion */
    if (!inst->In.Door) {
        inst->Out.Up = false;
        inst->Out.Down = false;
        return;
    }

    /*
     * Single-scan flow (matches the coroutine reference):
     *   IDLE → (scheduler) → MOVING → (arrival) → STOPPING → (door closed) → IDLE
     * All stages execute within one scan so a transition completes in a single
     * _cyclic call, matching the coroutine variant's observable behavior.
     */

    /* ── IDLE: Scheduler — find any Call[i]==T → TargetFloor=i, State=MOVING ── */
    if (inst->S.State == S_IDLE) {
        inst->Out.Up = false;
        inst->Out.Down = false;
        inst->Out.DoorOpen = false;

        for (int i = 0; i < FLOOR_COUNT; i++) {
            if (inst->In.Call[i]) {
                inst->S.TargetFloor = i;
                inst->S.State = S_MOVING;
                break;
            }
        }
    }

    /* ── MOVING: Motion + Arrival ── */
    if (inst->S.State == S_MOVING) {
        /* Motion: CurrentFloor<TargetFloor → Up=T. CurrentFloor>TargetFloor → Down=T */
        if (inst->S.CurrentFloor < inst->S.TargetFloor) {
            inst->Out.Up = true;
            inst->Out.Down = false;
        } else if (inst->S.CurrentFloor > inst->S.TargetFloor) {
            inst->Out.Up = false;
            inst->Out.Down = true;
        } else {
            inst->Out.Up = false;
            inst->Out.Down = false;
        }

        /* Arrival: Floor[TargetFloor]==T → Up=F, Down=F, DoorOpen=T, State=STOPPING */
        if (inst->In.Floor[inst->S.TargetFloor]) {
            inst->Out.Up = false;
            inst->Out.Down = false;
            inst->Out.DoorOpen = true;
            inst->S.CurrentFloor = inst->S.TargetFloor;
            inst->S.State = S_STOPPING;
        }
    }

    /* ── STOPPING: Reset — Door==T AND State==STOPPING → State=IDLE ── */
    if (inst->S.State == S_STOPPING) {
        inst->Out.Up = false;
        inst->Out.Down = false;
        inst->Out.DoorOpen = true;

        /* Transition to IDLE when door is closed and floor sensor no longer active */
        if (inst->In.Door && !inst->In.Floor[inst->S.TargetFloor]) {
            inst->Out.DoorOpen = false;
            inst->S.State = S_IDLE;
        }
    }
}
