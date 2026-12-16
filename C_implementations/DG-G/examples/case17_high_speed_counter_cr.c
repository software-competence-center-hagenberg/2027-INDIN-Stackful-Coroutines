#include <string.h>
/**
 * @file case17_high_speed_counter_cr.c
 * @brief High-Speed Counter Application — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #17 High-Speed Counter Application
 */

#include "case17_high_speed_counter.h"
#include "../common/cr.h"

static void high_speed_counter_coroutine(cr_t *cr)
{
    HighSpeedCounter_t *hsc = cr_inst(cr);

    while (true) {
        if (hsc->In.Reset) hsc->In.Pulses = 0;
        hsc->Out.Length = (plc_real_t)hsc->In.Pulses * hsc->Param.Scale;
        hsc->Out.Stopper = hsc->Out.Length >= hsc->Param.Target;

        cr_wait_until(cr, true);
    }
}

void case17_high_speed_counter_init(HighSpeedCounter_t *hsc)
{
    if (hsc == NULL) return;
    memset(hsc, 0, sizeof(*hsc));
    hsc->In.Pulses = 0;
    hsc->In.Reset = false;
    hsc->Out.Length = 0.0f;
    hsc->Out.Stopper = false;
    hsc->Param.Scale = 1.0f;
    hsc->Param.Target = 1000.0f;

    cr_setup(&hsc->cr, high_speed_counter_coroutine, NULL, hsc);
}

void case17_high_speed_counter_cyclic(HighSpeedCounter_t *hsc) {
    if (hsc == NULL) return;
    cr_run_scheduler(&hsc->cr, (void (*)(void *))case17_high_speed_counter_cyclic);
}
