/**
 * @file case16_oil_separator_cr.c
 * @brief Oil Separator / Centrifuge Control — Coroutine Variant (sp_coroutine library)
 *
 * Reactive coroutine style: update the continuous ramp, trip and valve
 * outputs once per scan, then yield. No switch-based dispatcher is needed.
 *
 * @requirement mapping: Case_Requirements.md -> Section #16 Oil Separator / Centrifuge Control
 */

#include "case16_oil_separator.h"
#include "../common/cr.h"

static void oil_separator_coroutine(cr_t *cr)
{
    OilSeparator_t *separator = cr_inst(cr);
    bool ramp_started = false;

    while (true) {
        /* Trip and valve limits remain reactive throughout the ramp. */
        separator->S.IsTripped = separator->In.Vib > separator->Param.VibLimit;
        if (separator->S.IsTripped) {
            separator->Out.Freq = 0.0f;
        } else if (!separator->In.Start) {
            separator->Out.Freq = 0.0f;
            separator->S.RampTimerStart = 0;
            ramp_started = false;
        } else if (!ramp_started) {
            plc_time_t now = get_current_time();
            separator->S.RampTimerStart = (now == 0) ? 1 : now;
            separator->Out.Freq = 0.01f;
            ramp_started = true;
        } else {
            plc_time_t elapsed = get_current_time() - separator->S.RampTimerStart;
            if (separator->Param.RampDuration && elapsed < separator->Param.RampDuration) {
                separator->Out.Freq = (plc_real_t)elapsed * 100.0f /
                                      separator->Param.RampDuration;
                if (separator->Out.Freq < 0.01f) separator->Out.Freq = 0.01f;
            } else {
                separator->Out.Freq = 100.0f;
            }
        }
        separator->Out.Valve = !separator->S.IsTripped &&
                               separator->In.Speed >= separator->Param.Target - 50.0f;
        sp_co_yield(cr->pool);
    }
}

void case16_oil_separator_init(OilSeparator_t *separator)
{
    if (separator == NULL) return;
    separator->In.Speed = 0.0f;
    separator->In.Vib = 0.0f;
    separator->In.Start = false;
    separator->Out.Freq = 0.0f;
    separator->Out.Valve = false;
    separator->Param.Target = 3000.0f;
    separator->Param.VibLimit = 10.0f;
    separator->Param.RampDuration = 60000;
    separator->S.RampTimerStart = 0;
    separator->S.IsTripped = false;

    cr_setup(&separator->cr, oil_separator_coroutine, separator);
}

void case16_oil_separator_cyclic(OilSeparator_t *separator)
{
    if (separator == NULL) return;
    CR_RUN(&separator->cr);
}
