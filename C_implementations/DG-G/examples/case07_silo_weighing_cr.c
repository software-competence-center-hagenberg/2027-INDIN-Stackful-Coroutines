#include <string.h>
/**
 * @file case07_silo_weighing_cr.c
 * @brief Silo Weighing System — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating.  No
 * early returns or switch-like guard patterns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #7 Silo Weighing System
 */

#include "case07_silo_weighing.h"
#include "../common/cr.h"

static void silo_weighing_coroutine(cr_t *cr)
{
    SiloWeighing_t *silo = cr_inst(cr);

    while (true) {
        /* 1. Weight Calculation */
        silo->S.NetWeight = silo->In.LoadCell - silo->Param.Tare;

        /* 2. Fill Monitoring — reactive, no state held between cycles */
        if (silo->S.NetWeight >= silo->Param.Target) {
            silo->Out.FillAlarm = true;
        } else {
            silo->Out.FillAlarm = false;
        }

        /* 3. Discharge Control — open valve while commanded and not empty */
        if (silo->In.CmdDischarge && silo->S.NetWeight > 0.1f) {
            silo->Out.Discharge = true;
        } else {
            silo->Out.Discharge = false;
        }

        cr_wait_until(cr, true);
    }
}

void case07_silo_weighing_init(SiloWeighing_t *silo)
{
    if (silo == NULL) return;
    memset(silo, 0, sizeof(*silo));
    silo->In.LoadCell = 0.0f;
    silo->In.CmdDischarge = false;
    silo->Out.Discharge = false;
    silo->Out.FillAlarm = false;
    silo->Param.Tare = 0.0f;
    silo->Param.Target = 1000.0f;
    silo->S.NetWeight = 0.0f;

    cr_setup(&silo->cr, silo_weighing_coroutine, NULL, silo);
}

void case07_silo_weighing_cyclic(SiloWeighing_t *silo) {
    if (silo == NULL) return;
    cr_run_scheduler(&silo->cr, (void (*)(void *))case07_silo_weighing_cyclic);
}
