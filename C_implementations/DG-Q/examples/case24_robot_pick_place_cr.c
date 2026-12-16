/**
 * @file case24_robot_pick_place_cr.c
 * @brief Robot Pick & Place — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #24
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The limit-switch / safety-zone fault lives in the scan callback: when a
 * fault is active the task is held, the joints are frozen, and scan
 * observation continues. The task restarts from IDLE once the fault clears.
 */

#include "case24_robot_pick_place.h"
#include "../common/plc_utils.h"

/* Simplified constant positions for all joints */
#define PICK_POS  0.0f
#define PLACE_POS 1.0f

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_robot_pick_place(cr_t *cr)
{
    RobotPickPlace_t *inst = (RobotPickPlace_t *)cr_inst(cr);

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
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_robot_pick_place(cr_t *cr)
{
    RobotPickPlace_t *inst = (RobotPickPlace_t *)cr_inst(cr);

    while (true) {
        /* ── IDLE: wait for object ── */
        inst->Out.Vac = false;
        for (int i = 0; i < JOINT_COUNT; i++) {
            inst->Out.Joint[i] = PICK_POS;
        }
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;

        cr_wait_until(cr, inst->In.Obj);

        /* ── PICK: vacuum on, move to pick position ── */
        inst->Out.Vac = true;
        for (int i = 0; i < JOINT_COUNT; i++) {
            inst->Out.Joint[i] = PICK_POS;
        }
        inst->S.State = S_PICK;
        inst->S.T_State = get_current_time();

        cr_wait_ms(cr, 500);

        /* ── PLACE: vacuum off, move to place position ── */
        inst->Out.Vac = false;
        for (int i = 0; i < JOINT_COUNT; i++) {
            inst->Out.Joint[i] = PLACE_POS;
        }
        inst->S.State = S_PLACE;
        inst->S.T_State = get_current_time();

        /* Arrived at place position after one scan */
        sp_co_yield(cr->pool);

        /* Back to IDLE */
        inst->S.State = S_IDLE;
        inst->S.T_State = 0;
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case24_robot_pick_place_init(RobotPickPlace_t *inst)
{
    if (!inst) return;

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

    cr_setup(&inst->cr, task_robot_pick_place, scan_robot_pick_place, inst);
}

void case24_robot_pick_place_cyclic(RobotPickPlace_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
