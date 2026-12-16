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

        /* Hold running until direction is cleared (cr_reset in cyclic handles safety) */
        cr_wait_until(cr, !esc->In.Dir);
    }
}

void case15_escalator_control_init(EscalatorControl_t *esc)
{
    if (esc == NULL) return;

    esc->In.Load = false;
    esc->In.EStop = true;
    esc->In.Dir = false;
    esc->Out.Motor = false;
    esc->Out.Brake = false;
    esc->S.BrakeDelay = 0;

    cr_setup(&esc->cr, escalator_control_coroutine, esc);
}

void case15_escalator_control_cyclic(EscalatorControl_t *esc)
{
    if (esc == NULL) return;

    /* Safety: Emergency Stop or Overload */
    if (!esc->In.EStop || esc->In.Load) {
        esc->Out.Motor = false;
        esc->Out.Brake = false;
        esc->S.BrakeDelay = 0;
        cr_reset(&esc->cr);
        return;
    }

    CR_RUN(&esc->cr);
}
