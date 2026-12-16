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

    sp_co_yield(cr->pool); /* arrival scan */
    e->S.DoorTimerStart = get_current_time();
    sp_co_yield(cr->pool); /* door-motion scan */
    while (!e->In.Door &&
           (!e->Param.DoorTimeout ||
            !plc_timer_expired(e->S.DoorTimerStart, e->Param.DoorTimeout))) {
        sp_co_yield(cr->pool);
    }

    e->Out.DoorOpen = false;
    e->S.DoorTimerStart = 0;
}

static void elevator_coroutine(cr_t *cr)
{
    ElevatorControl_t *e = cr_inst(cr);

    while (true) {
        /* IDLE: choose the next pending call without changing hardware inputs. */
        e->S.State = S_IDLE;
        e->Out.Up = e->Out.Down = e->Out.DoorOpen = false;
        int target = -1;
        while (target < 0) {
            for (int i = 0; i < 5; ++i) {
                if (e->S.CallPending[i]) {
                    target = i;
                    e->S.CallPending[i] = false;
                    break;
                }
            }
            if (target < 0) sp_co_yield(cr->pool);
        }
        e->S.TargetFloor = target;

        /* MOVING: keep safety checks live while waiting for arrival. */
        e->S.State = S_MOVING;
        do {
            e->Out.Up = e->In.Door && e->S.CurrentFloor < target;
            e->Out.Down = e->In.Door && e->S.CurrentFloor > target;
            sp_co_yield(cr->pool);
        } while (!e->In.Door ||
                 (!e->In.Floor[target] && e->S.CurrentFloor != target));

        /* STOPPING: open, allow a scan for door motion, then await closure. */
        e->S.State = S_STOPPING;
        e->Out.Up = e->Out.Down = false;
        door_wait(cr, e);
        e->S.State = S_IDLE;
        sp_co_yield(cr->pool);
    }
}

void case18_elevator_control_init(ElevatorControl_t *elevator)
{
    if (elevator == NULL) return;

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

    cr_setup(&elevator->cr, elevator_coroutine, elevator);
}

void case18_elevator_control_cyclic(ElevatorControl_t *elevator)
{
    if (elevator == NULL) return;
    if ((unsigned)elevator->S.State > S_STOPPING) {
        elevator->S.State = S_IDLE;
        elevator->Out.Up = elevator->Out.Down = elevator->Out.DoorOpen = false;
        cr_reset(&elevator->cr);
        return;
    }

    /* Pre-logic: sync pending calls from inputs */
    for (int i = 0; i < 5; i++) {
        elevator->S.CallPending[i] = elevator->S.CallPending[i] || elevator->In.Call[i];
    }

    /* Safety: door open interlock — no movement when door is open */
    if (!elevator->In.Door) {
        elevator->Out.Up   = false;
        elevator->Out.Down = false;
    }

    CR_RUN(&elevator->cr);

    /* Post-logic: update current floor from sensors */
    for (int i = 0; i < 5; i++) {
        if (elevator->In.Floor[i]) {
            elevator->S.CurrentFloor = i;
        }
    }
}
