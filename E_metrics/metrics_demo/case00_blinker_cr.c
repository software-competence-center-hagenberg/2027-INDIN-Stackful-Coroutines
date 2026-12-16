/**
 * @file case00_blinker_cr.c
 * @brief Blinking LED Control — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: docs/template/Blinker.md
 */

#include "case00_blinker.h"
#include "../common/cr.h"

static void blinker_coroutine(cr_t *cr)
{
    Blinker_t *blink = cr_inst(cr);

    while (true) {
        blink->Out.Led = true;
        cr_wait_ms(cr, blink->Param.BlinkTime);

        blink->Out.Led = false;
        cr_wait_ms(cr, blink->Param.BlinkTime);
    }
}

void case00_blinker_init(Blinker_t *blink)
{
    if (blink == NULL) return;

    blink->Out.Led = false;
    blink->Param.BlinkTime = 50;
    blink->S.State = S_ENABLE;
    blink->S.StateTimer = 0;

    cr_setup(&blink->cr, blinker_coroutine, blink);
}

void case00_blinker_cyclic(Blinker_t *blink)
{
    if (blink == NULL) return;
    CR_RUN(&blink->cr);
}
