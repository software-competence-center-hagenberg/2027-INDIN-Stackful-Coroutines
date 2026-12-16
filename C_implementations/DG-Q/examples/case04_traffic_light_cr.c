/**
 * @file case04_traffic_light_cr.c
 * @brief Traffic Light Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #4
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case04_traffic_light.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_traffic_light(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_traffic_light(cr_t *cr)
{
    TrafficLight_t *inst = (TrafficLight_t *)cr_inst(cr);

    while (true) {
        /* GREEN: wait for full green time, or early transition on PedBtn after 15s */
        inst->S.State = S_GREEN;
        inst->Out.LightGreen = true;
        inst->Out.LightYellow = false;
        inst->Out.LightRed = false;
        inst->Out.PedWalk = false;
        inst->S.T_State = get_current_time();

        {
            plc_time_t green_start = get_current_time();
            while (!(inst->In.PedBtn && plc_timer_expired(inst->S.T_State, 15000))
                   && !plc_timer_expired(green_start, inst->Param.TGreen)) {
                sp_co_yield(cr->pool);
            }
        }

        /* YELLOW: fixed duration */
        inst->S.State = S_YELLOW;
        inst->Out.LightGreen = false;
        inst->Out.LightYellow = true;
        inst->Out.LightRed = false;
        inst->Out.PedWalk = false;
        inst->S.T_State = get_current_time();

        cr_wait_ms(cr, inst->Param.TYellow);

        /* RED: fixed duration (pedestrian walk) */
        inst->S.State = S_RED;
        inst->Out.LightGreen = false;
        inst->Out.LightYellow = false;
        inst->Out.LightRed = true;
        inst->Out.PedWalk = true;
        inst->S.T_State = get_current_time();

        cr_wait_ms(cr, inst->Param.TRed);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case04_traffic_light_init(TrafficLight_t *inst)
{
    if (!inst) return;

    inst->In.PedBtn = false;

    inst->Out.LightRed = false;
    inst->Out.LightYellow = false;
    inst->Out.LightGreen = true;
    inst->Out.PedWalk = false;

    inst->Param.TGreen = 30000;
    inst->Param.TYellow = 3000;
    inst->Param.TRed = 10000;

    inst->S.State = S_GREEN;
    inst->S.T_State = 0;

    cr_setup(&inst->cr, task_traffic_light, scan_traffic_light, inst);
}

void case04_traffic_light_cyclic(TrafficLight_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
