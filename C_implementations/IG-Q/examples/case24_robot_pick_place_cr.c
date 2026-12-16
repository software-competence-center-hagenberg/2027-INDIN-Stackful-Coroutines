/**
 * @file case24_robot_pick_place_cr.c
 * @brief Industrial Robot Pick & Place — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating and
 * cr_wait_ms for timed phases.  No early returns, no switch, no
 * a switch-based dispatcher. S.State mirrors each phase for monitoring.
 *
 * @requirement mapping: Case_Requirements.md -> Section #24 Industrial Robot Pick & Place
 */

#include "case24_robot_pick_place.h"
#include "../common/cr.h"

static const plc_real_t POS_PICK[3]  = {10.0f, 20.0f, 5.0f};
static const plc_real_t POS_PLACE[3] = {50.0f, 60.0f, 5.0f};
static const plc_real_t POS_IDLE[3]  = {0.0f, 0.0f, 20.0f};

static void robot_coroutine(cr_t *cr)
{
    RobotPickPlace_t *r = cr_inst(cr);

    while (true) {
        /* IDLE: home position, wait for object */
        r->S.State = S_IDLE;
        r->Out.Vac = false;
        for (int i = 0; i < 3; i++) r->Out.Joint[i] = POS_IDLE[i];

        cr_wait_until(cr, r->In.Obj);

        /* PICK: move to pick position, engage vacuum */
        r->S.State = S_PICK;
        r->Out.Vac = true;
        for (int i = 0; i < 3; i++) r->Out.Joint[i] = POS_PICK[i];

        /* Dwell at pick for 500ms to grip */
        cr_wait_ms(cr, 500);

        /* PLACE: release vacuum, move to place */
        r->S.State = S_PLACE;
        r->Out.Vac = false;
        for (int i = 0; i < 3; i++) r->Out.Joint[i] = POS_PLACE[i];

        /* Dwell at place for 300ms to ensure release */
        cr_wait_ms(cr, 300);
        r->S.State = S_IDLE;
        for (int i = 0; i < 3; i++) r->Out.Joint[i] = POS_IDLE[i];
        sp_co_yield(cr->pool);
    }
}

void case24_robot_pick_place_init(RobotPickPlace_t *robot)
{
    if (robot == NULL) return;

    robot->In.Obj         = false;
    robot->In.SafetyZone  = true;
    for (int i = 0; i < 3; i++) {
        robot->In.Lim[i]      = false;
        robot->Out.Joint[i]   = 0.0f;
    }
    robot->Out.Vac = false;
    robot->S.State = S_IDLE;
    robot->S.StateTimerStart = 0;

    cr_setup(&robot->cr, robot_coroutine, robot);
}

void case24_robot_pick_place_cyclic(RobotPickPlace_t *robot)
{
    if (robot == NULL) return;

    if ((unsigned)robot->S.State > S_FAULT) {
        robot->S.State = S_IDLE;
        robot->Out.Vac = false;
        cr_reset(&robot->cr);
        return;
    }

    /* Safety interlock: limits or safety zone breach — immediate fault */
    {
        bool safety_ok = robot->In.SafetyZone;
        for (int i = 0; i < 3; i++) {
            if (robot->In.Lim[i]) { safety_ok = false; break; }
        }

        if (!safety_ok) {
            robot->S.State = S_FAULT;
            robot->Out.Vac = false;
            cr_reset(&robot->cr);
            return;
        }
    }

    if (robot->S.State == S_FAULT) {
        robot->S.State = S_IDLE;
        robot->Out.Vac = false;
        for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_IDLE[i];
        return;
    }

    CR_RUN(&robot->cr);
}
