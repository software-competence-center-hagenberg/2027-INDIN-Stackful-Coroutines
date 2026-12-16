#include <string.h>
/**
 * @file case18_elevator_control_cr.c
 * @brief Elevator Control — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #18 Elevator Control
 */

#include "case18_elevator_control.h"
#include "../common/cr.h"

/* ── Door-open-wait helper ── */
static void door_wait(cr_t *cr, ElevatorControl_t *e)
{
    e->Out.DoorOpen = true;
    cr_wait_until(cr, true);

    plc_time_t start = get_current_time();
    if (start == 0) start = 1;
    while (!e->In.Door &&
           (!e->Param.DoorTimeout ||
            !plc_timer_expired(start, e->Param.DoorTimeout))) {
        cr_wait_until(cr, true);
    }

    e->Out.DoorOpen = false;
}

static void elevator_coroutine(cr_t *cr)
{
    ElevatorControl_t *e = cr_inst(cr);

    while (true) {
        for (int i = 0; i < 5; ++i) {
            e->S.CallPending[i] = e->S.CallPending[i] || e->In.Call[i];
            if (e->In.Floor[i]) e->S.CurrentFloor = i;
        }

        /* IDLE: wait for a call */
        e->S.State = S_IDLE;
        e->Out.Up       = false;
        e->Out.Down     = false;
        e->Out.DoorOpen = false;

        {
            int target = -1;
            for (int i = 0; i < 5; i++) {
                if (e->S.CallPending[i]) {
                    e->S.CallPending[i] = false;
                    target = i;
                    break;
                }
            }

            if (target < 0) {
                cr_wait_until(cr, true);
                continue;
            }

            e->S.TargetFloor = target;

            /* Already at target — open door, wait for passenger, then loop */
            if (target == e->S.CurrentFloor) {
                e->S.State = S_STOPPING;
                door_wait(cr, e);
                continue;
            }
        }

        /* MOVING: move toward target floor */
        e->S.State = S_MOVING;
        e->Out.DoorOpen = false;

        if (e->S.CurrentFloor < e->S.TargetFloor) {
            e->Out.Up   = true;
            e->Out.Down = false;
        } else {
            e->Out.Up   = false;
            e->Out.Down = true;
        }

        while (!e->In.Floor[e->S.TargetFloor]) {
            for (int i = 0; i < 5; ++i) if (e->In.Floor[i]) e->S.CurrentFloor = i;
            /* Interlock: door opened mid-travel (emergency) — stop motors */
            if (!e->In.Door) {
                e->Out.Up   = false;
                e->Out.Down = false;
            } else if (e->S.CurrentFloor < e->S.TargetFloor) {
                e->Out.Up   = true;
                e->Out.Down = false;
            } else {
                e->Out.Up   = false;
                e->Out.Down = true;
            }
            cr_wait_until(cr, true);
        }

        /* STOPPING: doors open, wait for passenger or timeout */
        e->S.State = S_STOPPING;
        door_wait(cr, e);
    }
}

void case18_elevator_control_init(ElevatorControl_t *elevator)
{
    if (elevator == NULL) return;
    memset(elevator, 0, sizeof(*elevator));

    for (int i = 0; i < 5; i++) {
        elevator->In.Call[i]         = false;
        elevator->In.Floor[i]        = false;
        elevator->S.CallPending[i]   = false;
    }
    elevator->In.Door  = true;
    elevator->Out.Up        = false;
    elevator->Out.Down      = false;
    elevator->Out.DoorOpen  = false;
    elevator->Param.DoorTimeout = 10000;
    elevator->S.CurrentFloor = 0;
    elevator->S.TargetFloor  = 0;
    elevator->S.State        = S_IDLE;
    elevator->S.DoorTimerStart = 0;

    cr_setup(&elevator->cr, elevator_coroutine, NULL, elevator);
}

void case18_elevator_control_cyclic(ElevatorControl_t *elevator) {
    if (elevator == NULL) return;
    cr_run_scheduler(&elevator->cr, (void (*)(void *))case18_elevator_control_cyclic);
}
