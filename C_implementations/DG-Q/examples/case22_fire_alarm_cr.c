/**
 * @file case22_fire_alarm_cr.c
 * @brief Fire Alarm Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #22
 *
 * No FSM — the task runs a per-scan evaluation loop. Each scan it
 * recomputes zone confirmation and updates outputs. There is no safety
 * interlock that stops the scan loop, so the scan callback always returns
 * true (a fire alarm must always respond).
 */

#include "case22_fire_alarm.h"
#include "../common/plc_utils.h"

/* ── Scan callback: no safety interlock — fire alarm must always respond ── */

static bool scan_fire_alarm(cr_t *cr)
{
    (void)cr;
    return true;
}

/* ── Coroutine task: per-scan evaluation ───────────────────────────────── */

static void task_fire_alarm(cr_t *cr)
{
    FireAlarm_t *inst = (FireAlarm_t *)cr_inst(cr);

    while (true) {
        /* Per-zone fire confirmation: Smoke AND Heat */
        bool any_confirmed = false;
        for (int z = 0; z < ZONE_COUNT; z++) {
            inst->S.FireConfirmed[z] = inst->In.Smoke[z] && inst->In.Heat[z];
            if (inst->S.FireConfirmed[z]) {
                any_confirmed = true;
            }
        }

        if (any_confirmed) {
            inst->Out.Siren = true;
            inst->Out.Doors = true;
            inst->Out.HVAC_Off = true;
        } else {
            if (inst->In.Reset) {
                inst->Out.Siren = false;
            }
            inst->Out.Doors = false;
            inst->Out.HVAC_Off = false;
        }

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case22_fire_alarm_init(FireAlarm_t *inst)
{
    if (!inst) return;

    for (int z = 0; z < ZONE_COUNT; z++) {
        inst->In.Smoke[z] = false;
        inst->In.Heat[z] = false;
        inst->S.FireConfirmed[z] = false;
    }
    inst->In.Reset = false;

    inst->Out.Siren = false;
    inst->Out.Doors = false;
    inst->Out.HVAC_Off = false;

    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_fire_alarm, scan_fire_alarm, inst);
}

void case22_fire_alarm_cyclic(FireAlarm_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
