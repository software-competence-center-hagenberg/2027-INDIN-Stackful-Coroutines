#include <string.h>
/**
 * @file case21_agv_docking_cr.c
 * @brief AGV Docking Station — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #21 AGV Docking Station
 */

#include "case21_agv_docking.h"
#include "../common/cr.h"

static void agv_coroutine(cr_t *cr)
{
    AGVDocking_t *a = cr_inst(cr);

    while (true) {

        /* IDLE: wait for AGV approach */
        a->S.State      = S_IDLE;
        a->Out.Clamp    = false;
        a->Out.Charge   = false;
        a->Out.SlowDown = false;

        cr_wait_until(cr, a->In.Approach);

        /* APPROACH: slow down, wait for dock contact */
        a->S.State      = S_APPROACH;
        a->Out.SlowDown = true;

        cr_wait_until(cr, a->In.Docked);

        /* LOCKING: engage clamp, wait for electrical contact */
        a->S.State      = S_LOCKING;
        a->Out.Clamp    = true;

        cr_wait_until(cr, a->In.Contact);

        /* CHARGING: charge enabled, clamp held */
        a->S.State      = S_CHARGING;
        a->Out.Charge   = true;
        a->Out.SlowDown = false;

        /* Stay here until dock is lost (handled by cyclic interlock) */
        while (true) {
            cr_wait_until(cr, true);
        }
    }
}

static bool scan_case21(cr_t *cr) {
    AGVDocking_t *inst = cr_inst(cr);
    if (!inst->In.Docked && inst->S.State != S_IDLE && inst->S.State != S_APPROACH) { inst->Out.Clamp = false; inst->Out.Charge = false; inst->Out.SlowDown = false; inst->S.State = S_IDLE; return false; }
    return true;
}

void case21_agv_docking_init(AGVDocking_t *agv)
{
    if (agv == NULL) return;
    memset(agv, 0, sizeof(*agv));

    agv->In.Approach = false;
    agv->In.Docked   = false;
    agv->In.Contact  = false;
    agv->Out.Clamp    = false;
    agv->Out.Charge   = false;
    agv->Out.SlowDown = false;
    agv->S.State      = S_IDLE;

    cr_setup(&agv->cr, agv_coroutine, scan_case21, agv);
}

void case21_agv_docking_cyclic(AGVDocking_t *agv) {
    if (agv == NULL) return;
    cr_run_scheduler(&agv->cr, (void (*)(void *))case21_agv_docking_cyclic);
}
