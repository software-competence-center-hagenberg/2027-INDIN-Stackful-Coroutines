/**
 * @file case12_batch_mixing_cr.c
 * @brief Batch Mixing Process — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #12 Batch Mixing Process
 */

#include "case12_batch_mixing.h"
#include "../common/cr.h"

static void mixing_coroutine(cr_t *cr)
{
    BatchMixing_t *m = cr_inst(cr);

    while (true) {
        /* IDLE -> FILL1 */
        m->S.State = S4_IDLE;
        m->Out.V1 = m->Out.V2 = m->Out.Mixer = false;
        cr_wait_until(cr, m->In.Start);
        m->S.State = S1_FILL1;
        m->Out.V1 = true;
        cr_wait_next(cr, m->In.Lev1);

        /* FILL2 -> MIX */
        m->Out.V1 = false;
        m->S.State = S2_FILL2;
        m->Out.V2 = true;
        cr_wait_next(cr, m->In.Lev2);
        m->Out.V2 = false;
        m->S.State = S3_MIX;
        m->Out.Mixer = true;
        m->S.MixTimerStart = get_current_time();
        cr_wait_ms(cr, m->Param.TMix);

        m->Out.Mixer = false;
        m->S.State = S4_IDLE;
        sp_co_yield(cr->pool);
    }
}

void case12_batch_mixing_init(BatchMixing_t *mixer)
{
    if (mixer == NULL) return;

    mixer->In.Lev1  = false;
    mixer->In.Lev2  = false;
    mixer->In.Start = false;
    mixer->Out.V1    = false;
    mixer->Out.V2    = false;
    mixer->Out.Mixer = false;
    mixer->Param.TMix = 60000;
    mixer->S.State = S4_IDLE;
    mixer->S.MixTimerStart = 0;

    cr_setup(&mixer->cr, mixing_coroutine, mixer);
}

void case12_batch_mixing_cyclic(BatchMixing_t *mixer)
{
    if (mixer == NULL) return;
    if ((unsigned)mixer->S.State > S4_IDLE) {
        mixer->S.State = S4_IDLE;
        mixer->Out.V1 = mixer->Out.V2 = mixer->Out.Mixer = false;
        cr_reset(&mixer->cr);
        return;
    }

    /* Interlock: Mixer must be FALSE if any filling valve is TRUE */
    if (mixer->Out.V1 || mixer->Out.V2) {
        mixer->Out.Mixer = false;
    }

    CR_RUN(&mixer->cr);
}
