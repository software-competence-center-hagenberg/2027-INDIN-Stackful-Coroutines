#include <string.h>
/**
 * @file case15_escalator_control_cr.c
 * @brief Escalator Control Logic — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating and
 * cr_wait_ms for timed delays.  No switch, no break for state transitions,
 * no early returns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #15 Escalator Control Logic
 */

#include "case15_escalator_control.h"
#include "../common/cr.h"

static void escalator_control_coroutine(cr_t *cr)
{
    EscalatorControl_t *esc = cr_inst(cr);

    while (true) {
        /* IDLE: outputs off, wait for direction command */
        esc->Out.Motor = false;
        esc->Out.Brake = false;
        esc->S.BrakeDelay = 0;

        cr_wait_until(cr, esc->In.Dir);

        /* BRAKE RELEASE: release brake first, then wait for delay */
        esc->Out.Brake = true;
        esc->Out.Motor = false;

        cr_wait_ms(cr, 100);

        /* RUNNING: motor on, brake released */
        esc->Out.Motor = true;

        /* Hold running until direction clears; scan checks safety each cycle. */
        cr_wait_until(cr, !esc->In.Dir);
    }
}

static bool scan_case15(cr_t *cr) {
    EscalatorControl_t *inst = cr_inst(cr);
    if (!inst->In.EStop || inst->In.Load) { inst->Out.Motor = false; inst->Out.Brake = false; inst->S.BrakeDelay = 0; return false; }
    return true;
}

void case15_escalator_control_init(EscalatorControl_t *esc)
{
    if (esc == NULL) return;
    memset(esc, 0, sizeof(*esc));

    esc->In.Load = false;
    esc->In.EStop = true;
    esc->In.Dir = false;
    esc->Out.Motor = false;
    esc->Out.Brake = false;
    esc->S.BrakeDelay = 0;

    cr_setup(&esc->cr, escalator_control_coroutine, scan_case15, esc);
}

void case15_escalator_control_cyclic(EscalatorControl_t *esc) {
    if (esc == NULL) return;
    cr_run_scheduler(&esc->cr, (void (*)(void *))case15_escalator_control_cyclic);
}
