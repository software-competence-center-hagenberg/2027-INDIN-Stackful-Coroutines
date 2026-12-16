/**
 * @file case03_motor_stardelta_cr.c
 * @brief 3-Phase Motor Star-Delta Starter — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating and
 * cr_wait_ms for timed phases.  No early returns, no switch, no
 * a switch-based dispatcher. S.State mirrors each phase for monitoring.
 *
 * @requirement mapping: Case_Requirements.md -> Section #3 3-Phase Motor Start/Stop (Star-Delta)
 */

#include "case03_motor_stardelta.h"
#include "../common/cr.h"

static void motor_stardelta_coroutine(cr_t *cr)
{
    MotorStarDelta_t *motor = cr_inst(cr);

    while (true) {
        /* OFF: wait for start (all outputs off) */
        motor->S.State = S_OFF;
        motor->Out.MainCont = false;
        motor->Out.StarCont = false;
        motor->Out.DeltaCont = false;

        cr_wait_until(cr, motor->In.StartBtn && motor->In.EStop && !motor->In.Overload);

        /* STAR phase */
        motor->S.State = S_STAR;
        motor->S.PhaseTimerStart = get_current_time();
        motor->Out.MainCont = true;
        motor->Out.StarCont = true;
        motor->Out.DeltaCont = false;

        cr_wait_ms(cr, motor->Param.TStar);

        /* DWELL phase (star contactor opened, brief dead time) */
        motor->S.State = S_DWELL;
        motor->S.PhaseTimerStart = get_current_time();
        motor->Out.StarCont = false;

        cr_wait_ms(cr, motor->Param.TDwell);

        /* DELTA phase */
        motor->S.State = S_DELTA;
        motor->Out.DeltaCont = true;

        /* Run in delta until reset (cr_reset in cyclic restarts the loop) */
        cr_wait_until(cr, false);  /* wait forever — cyclic resets on stop */
    }
}

void case03_motor_stardelta_init(MotorStarDelta_t *motor)
{
    if (motor == NULL) return;

    motor->In.StartBtn  = false;
    motor->In.StopBtn   = false;
    motor->In.Overload  = false;
    motor->In.EStop     = true;
    motor->Out.MainCont = false;
    motor->Out.StarCont = false;
    motor->Out.DeltaCont = false;
    motor->Param.TStar  = 5000;
    motor->Param.TDwell = 500;
    motor->S.State = S_OFF;
    motor->S.PhaseTimerStart = 0;

    cr_setup(&motor->cr, motor_stardelta_coroutine, motor);
}

void case03_motor_stardelta_cyclic(MotorStarDelta_t *motor)
{
    if (motor == NULL) return;

    /* Global Stop / Safety (High Priority) */
    if (motor->In.StopBtn || motor->In.Overload || !motor->In.EStop ||
        (unsigned)motor->S.State > S_DELTA) {
        motor->Out.MainCont = false;
        motor->Out.StarCont = false;
        motor->Out.DeltaCont = false;
        motor->S.State = S_OFF;
        cr_reset(&motor->cr);
        return;
    }

    CR_RUN(&motor->cr);
}
