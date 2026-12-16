#include <string.h>
/**
 * @file case14_redundant_pump_cr.c
 * @brief Redundant Pump Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating.  No
 * early returns or switch-like guard patterns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #14 Redundant Pump Control (Duty/Standby)
 */

#include "case14_redundant_pump.h"
#include "../common/cr.h"

static void redundant_pump_coroutine(cr_t *cr)
{
    RedundantPump_t *pump = cr_inst(cr);

    while (true) {
        plc_bool_t need_pump = (pump->In.Press < pump->Param.Threshold);

        if (need_pump) {
            if (pump->S.LeadPump == 1) {
                pump->Out.P1 = !pump->In.P1_Fault;
                pump->Out.P2 = (pump->In.P1_Fault && !pump->In.P2_Fault);
            } else {
                pump->Out.P2 = !pump->In.P2_Fault;
                pump->Out.P1 = (pump->In.P2_Fault && !pump->In.P1_Fault);
            }
        } else {
            pump->Out.P1 = false;
            pump->Out.P2 = false;
        }

        /* Lead-lag rotation on falling edge */
        if (pump->S.NeedPumpPrev == true && need_pump == false) {
            pump->S.LeadPump = (pump->S.LeadPump == 1) ? 2 : 1;
        }
        pump->S.NeedPumpPrev = need_pump;

        cr_wait_until(cr, true);
    }
}

void case14_redundant_pump_init(RedundantPump_t *pump)
{
    if (pump == NULL) return;
    memset(pump, 0, sizeof(*pump));
    pump->In.Press = 0.0f;
    pump->In.P1_Fault = false;
    pump->In.P2_Fault = false;
    pump->Out.P1 = false;
    pump->Out.P2 = false;
    pump->Param.Threshold = 5.0f;
    pump->S.LeadPump = 1;
    pump->S.NeedPumpPrev = false;

    cr_setup(&pump->cr, redundant_pump_coroutine, NULL, pump);
}

void case14_redundant_pump_cyclic(RedundantPump_t *pump) {
    if (pump == NULL) return;
    cr_run_scheduler(&pump->cr, (void (*)(void *))case14_redundant_pump_cyclic);
}
