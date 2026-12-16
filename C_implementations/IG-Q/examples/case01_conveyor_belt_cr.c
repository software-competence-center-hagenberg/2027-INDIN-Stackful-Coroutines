/**
 * @file case01_conveyor_belt_cr.c
 * @brief Conveyor Belt Control — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #1 Conveyor Belt Control
 */

#include "case01_conveyor_belt.h"
#include "../common/cr.h"

static plc_bool_t wait_jam_timeout(cr_t *cr, ConveyorBelt_t *belt)
{
    plc_time_t start = get_current_time();
    while (belt->In.JamSensor && !plc_timer_expired(start, belt->Param.JamTimeout)) {
        sp_co_yield(cr->pool);
    }
    return belt->In.JamSensor;   /* true = expired while still jammed */
}

static void conveyor_coroutine(cr_t *cr)
{
    ConveyorBelt_t *belt = cr_inst(cr);

    while (true) {
        /* IDLE: wait for a start, preserving the running latch afterwards. */
        belt->S.State = S_IDLE;
        belt->Out.ConveyorMotor = false;
        belt->Out.FaultLamp = false;
        cr_wait_until(cr, belt->In.StartBtn && !belt->In.JamSensor);

        belt->S.State = S_RUNNING;
        belt->Out.ConveyorMotor = true;
        while (true) {
            cr_wait_next(cr, belt->In.JamSensor);
            if (!wait_jam_timeout(cr, belt)) continue;

            /* FAULT: reset acknowledges the fault before a new start. */
            belt->S.State = S_FAULT;
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = true;
            cr_wait_next(cr, !belt->In.JamSensor && belt->In.StartBtn);
            belt->S.State = S_IDLE;
            belt->Out.FaultLamp = false;
            sp_co_yield(cr->pool);
            break;
        }
    }
}

void case01_conveyor_belt_init(ConveyorBelt_t *belt)
{
    if (belt == NULL) return;

    belt->In.StartBtn   = false;
    belt->In.StopBtn    = false;
    belt->In.JamSensor  = false;
    belt->In.EStop      = true;
    belt->Out.ConveyorMotor = false;
    belt->Out.FaultLamp     = false;
    belt->Param.JamTimeout  = 5000;
    belt->S.State           = S_IDLE;
    belt->S.JamTimerStart   = 0;

    cr_setup(&belt->cr, conveyor_coroutine, belt);
}

void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt)
{
    if (belt == NULL) return;

    /* Safety: Emergency Stop */
    if (!belt->In.EStop || (unsigned)belt->S.State > S_FAULT) {
        belt->S.State = S_IDLE;
        belt->Out.ConveyorMotor = false;
        cr_reset(&belt->cr);
        return;
    }

    /* Global Stop */
    if (belt->In.StopBtn) {
        belt->S.State = S_IDLE;
        belt->Out.ConveyorMotor = false;
        belt->Out.FaultLamp     = false;
        cr_reset(&belt->cr);
        return;
    }

    CR_RUN(&belt->cr);
}
