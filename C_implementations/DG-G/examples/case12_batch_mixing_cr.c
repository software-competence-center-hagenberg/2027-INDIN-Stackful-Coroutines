#include <string.h>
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

        /* IDLE: wait for start */
        m->S.State = S4_IDLE;
        m->Out.V1    = false;
        m->Out.V2    = false;
        m->Out.Mixer = false;

        cr_wait_until(cr, m->In.Start);

        /* FILL1: open V1 until level 1 reached */
        m->S.State = S1_FILL1;
        m->Out.V1 = true;

        cr_wait_until(cr, m->In.Lev1);

        m->Out.V1 = false;

        /* FILL2: open V2 until level 2 reached */
        m->S.State = S2_FILL2;
        m->Out.V2 = true;

        cr_wait_until(cr, m->In.Lev2);

        m->Out.V2 = false;

        /* MIX: run mixer for TMix duration */
        m->S.State = S3_MIX;
        m->S.MixTimerStart = get_current_time();
        m->Out.Mixer = true;

        cr_wait_ms(cr, m->Param.TMix);

        m->Out.Mixer = false;
    }
}

void case12_batch_mixing_init(BatchMixing_t *mixer)
{
    if (mixer == NULL) return;
    memset(mixer, 0, sizeof(*mixer));

    mixer->In.Lev1  = false;
    mixer->In.Lev2  = false;
    mixer->In.Start = false;
    mixer->Out.V1    = false;
    mixer->Out.V2    = false;
    mixer->Out.Mixer = false;
    mixer->Param.TMix = 60000;

    cr_setup(&mixer->cr, mixing_coroutine, NULL, mixer);
}

void case12_batch_mixing_cyclic(BatchMixing_t *mixer) {
    if (mixer == NULL) return;
    cr_run_scheduler(&mixer->cr, (void (*)(void *))case12_batch_mixing_cyclic);
}
