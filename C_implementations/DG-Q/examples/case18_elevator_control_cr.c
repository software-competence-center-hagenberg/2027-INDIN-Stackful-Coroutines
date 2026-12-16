/**
 * @file case18_elevator_control_cr.c
 * @brief Elevator Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #18
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case18_elevator_control.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_elevator_control(cr_t *cr)
{
    ElevatorControl_t *inst = (ElevatorControl_t *)cr_inst(cr);

    /* Safety interlock: Door open (NC: Door==F means open) → stop motion */
    if (!inst->In.Door) {
        inst->Out.Up = false;
        inst->Out.Down = false;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_elevator_control(cr_t *cr)
{
    ElevatorControl_t *inst = (ElevatorControl_t *)cr_inst(cr);

    while (true) {
        /* ── IDLE: wait for a call ── */
        inst->S.State = S_IDLE;
        inst->Out.Up = false;
        inst->Out.Down = false;
        inst->Out.DoorOpen = false;

        /* Wait until any call is active */
        cr_wait_until(cr,
            inst->In.Call[0] || inst->In.Call[1] || inst->In.Call[2] ||
            inst->In.Call[3] || inst->In.Call[4]);

        /* Scheduler: find the first active call */
        for (int i = 0; i < FLOOR_COUNT; i++) {
            if (inst->In.Call[i]) {
                inst->S.TargetFloor = i;
                break;
            }
        }

        /* ── MOVING: drive toward target floor ── */
        inst->S.State = S_MOVING;
        while (true) {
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

            /* Arrival: Floor[TargetFloor]==T */
            if (inst->In.Floor[inst->S.TargetFloor]) {
                inst->Out.Up = false;
                inst->Out.Down = false;
                inst->Out.DoorOpen = true;
                inst->S.CurrentFloor = inst->S.TargetFloor;
                inst->S.State = S_STOPPING;
                break;
            }

            sp_co_yield(cr->pool);
        }

        /* ── STOPPING: wait for door closed and floor sensor clear ── */
        cr_wait_until(cr, inst->In.Door && !inst->In.Floor[inst->S.TargetFloor]);

        inst->Out.DoorOpen = false;
        inst->S.State = S_IDLE;
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case18_elevator_control_init(ElevatorControl_t *inst)
{
    if (!inst) return;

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

    cr_setup(&inst->cr, task_elevator_control, scan_elevator_control, inst);
}

void case18_elevator_control_cyclic(ElevatorControl_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
