#include <string.h>
/**
 * @file case22_fire_alarm_cr.c
 * @brief Fire Alarm System — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating.  No
 * switch, no break for state transitions, no early returns inside the
 * coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #22 Fire Alarm System with Zone Control
 */

#include "case22_fire_alarm.h"
#include "../common/cr.h"

/* Helper: recompute per-zone FireConfirmed flags and report if any zone is active */
static bool any_confirmed_fire(FireAlarm_t *fa)
{
    bool any = false;
    for (int z = 0; z < 5; z++) {
        fa->S.FireConfirmed[z] = fa->In.Smoke[z] && fa->In.Heat[z];
        if (fa->S.FireConfirmed[z])
            any = true;
    }
    return any;
}

static void fire_alarm_coroutine(cr_t *cr)
{
    FireAlarm_t *fa = cr_inst(cr);

    while (true) {
        /* --- NORMAL: wait for any zone to confirm fire (Smoke AND Heat) --- */
        /* FireConfirmed flags are recomputed each scan via any_confirmed_fire() */
        cr_wait_until(cr, any_confirmed_fire(fa));

        /* --- ALARM: fire detected — activate all safety outputs --- */
        fa->Out.Siren    = true;
        fa->Out.Doors    = true;
        fa->Out.HVAC_Off = true;

        /* Wait until all confirmed fires have cleared */
        cr_wait_until(cr, !any_confirmed_fire(fa));

        /* --- POST-ALARM: fire cleared but safety outputs (Doors, HVAC_Off)
         *    remain latched.  Wait for manual reset. */
        cr_wait_until(cr, fa->In.Reset);

        /* --- RESET: only clear the siren per spec.
         *    Doors and HVAC_Off require a separate manual procedure. */
        fa->Out.Siren = false;

        /* Loop back to normal monitoring */
    }
}

void case22_fire_alarm_init(FireAlarm_t *fa)
{
    if (fa == NULL) return;
    memset(fa, 0, sizeof(*fa));
    for (int i = 0; i < 5; i++) {
        fa->In.Smoke[i] = false;
        fa->In.Heat[i]  = false;
        fa->S.FireConfirmed[i] = false;
    }
    fa->In.Reset = false;
    fa->Out.Siren    = false;
    fa->Out.Doors    = false;
    fa->Out.HVAC_Off = false;

    cr_setup(&fa->cr, fire_alarm_coroutine, NULL, fa);
}

void case22_fire_alarm_cyclic(FireAlarm_t *fa) {
    if (fa == NULL) return;
    cr_run_scheduler(&fa->cr, (void (*)(void *))case22_fire_alarm_cyclic);
}
