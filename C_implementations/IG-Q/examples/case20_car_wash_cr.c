/**
 * @file case20_car_wash_cr.c
 * @brief Automatic Car Wash Station — Coroutine Variant (pure linear flow)
 *
 * Uses a single while(1) loop with sequential cr_wait_* calls instead of
 * a switch-based FSM.  The sp_coroutine library preserves the call stack
 * across yields, so each cr_wait_* returns exactly where it was called.
 *
 * @requirement mapping: Case_Requirements.md -> Section #20 Automatic Car Wash Station
 */

#include "case20_car_wash.h"
#include "../common/cr.h"

static void wash_coroutine(cr_t *cr)
{
    CarWash_t *w = cr_inst(cr);

    while (true) {

        /* ---- IDLE ----
         * All outputs off; wait for a vehicle to arrive. */
        w->S.State    = S_IDLE;
        w->Out.Conv   = false;
        w->Out.Spray  = false;
        w->Out.Dry    = false;

        cr_wait_until(cr, w->In.Veh);

        /* ---- ENTRY ----
         * Start conveyor to pull vehicle into position; wait until it
         * passes the sensor (Veh goes false), meaning it has entered. */
        w->S.State = S_ENTRY;
        w->Out.Conv  = true;
        w->Out.Spray = false;
        w->Out.Dry   = false;

        cr_wait_next(cr, !w->In.Veh);

        w->Out.Conv = false;

        /* ---- WASH ----
         * Spray water for the configured wash duration. */
        w->S.State = S_WASH;
        w->Out.Spray = true;
        w->Out.Dry   = false;

        cr_wait_ms(cr, w->Param.TWash);

        w->Out.Spray = false;

        /* ---- DRY ----
         * Blow air for the configured dry duration. */
        w->S.State = S_DRY;
        w->Out.Dry = true;

        cr_wait_ms(cr, w->Param.TDry);

        w->Out.Dry = false;

        /* ---- EXIT ----
         * Run conveyor until vehicle has left the station. */
        w->S.State = S_EXIT;
        w->Out.Conv = true;

        cr_wait_next(cr, !w->In.Veh);
        w->S.State = S_IDLE;
        w->Out.Conv = false;
        sp_co_yield(cr->pool);
    }
}

void case20_car_wash_init(CarWash_t *wash)
{
    if (wash == NULL) return;

    wash->In.Veh     = false;
    wash->In.Curtain = true;
    wash->Out.Spray  = false;
    wash->Out.Dry    = false;
    wash->Out.Conv   = false;
    wash->Param.TWash = 30000;
    wash->Param.TDry  = 20000;
    wash->S.State = S_IDLE;
    wash->S.StateTimerStart = 0;

    cr_setup(&wash->cr, wash_coroutine, wash);
}

void case20_car_wash_cyclic(CarWash_t *wash)
{
    if (wash == NULL) return;

    /* Safety: curtain breached */
    if (!wash->In.Curtain || (unsigned)wash->S.State > S_EXIT) {
        wash->S.State = S_IDLE;
        wash->Out.Conv  = false;
        wash->Out.Spray = false;
        wash->Out.Dry   = false;
        cr_reset(&wash->cr);
        return;
    }

    CR_RUN(&wash->cr);
}
