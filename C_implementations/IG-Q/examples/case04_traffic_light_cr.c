/**
 * @file case04_traffic_light_cr.c
 * @brief Traffic Light Controller — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #4 Traffic Light Controller
 */

#include "case04_traffic_light.h"
#include "../common/cr.h"

static void traffic_light_coroutine(cr_t *cr)
{
    TrafficLight_t *tl = cr_inst(cr);

    while (true) {

        /* GREEN */
        tl->S.State = S_GREEN;
        tl->Out.LightGreen  = true;
        tl->Out.LightYellow = false;
        tl->Out.LightRed    = false;
        tl->Out.PedWalk     = false;

        {
            plc_time_t start = get_current_time();
            while (!plc_timer_expired(start, tl->Param.TGreen)
                   && !(tl->In.PedBtn && plc_timer_expired(start, 15000))) {
                sp_co_yield(cr->pool);
            }
        }

        /* YELLOW */
        tl->S.State = S_YELLOW;
        tl->Out.LightGreen  = false;
        tl->Out.LightYellow = true;
        tl->Out.LightRed    = false;
        tl->Out.PedWalk     = false;

        cr_wait_ms(cr, tl->Param.TYellow);

        /* RED + PEDESTRIAN WALK */
        tl->S.State = S_RED;
        tl->Out.LightGreen  = false;
        tl->Out.LightYellow = false;
        tl->Out.LightRed    = true;
        tl->Out.PedWalk     = true;

        cr_wait_ms(cr, tl->Param.TRed);
    }
}

void case04_traffic_light_init(TrafficLight_t *tl)
{
    if (tl == NULL) return;

    tl->In.PedBtn = false;
    tl->Out.LightRed    = false;
    tl->Out.LightYellow = false;
    tl->Out.LightGreen  = true;
    tl->Out.PedWalk     = false;
    tl->Param.TGreen    = 30000;
    tl->Param.TYellow   = 5000;
    tl->Param.TRed      = 30000;
    tl->S.State = S_GREEN;
    tl->S.StateTimerStart = get_current_time();

    cr_setup(&tl->cr, traffic_light_coroutine, tl);
}

void case04_traffic_light_cyclic(TrafficLight_t *tl)
{
    if (tl == NULL) return;
    if ((unsigned)tl->S.State > S_RED) {
        tl->S.State = S_GREEN;
        tl->Out.LightGreen = true;
        tl->Out.LightYellow = tl->Out.LightRed = tl->Out.PedWalk = false;
        cr_reset(&tl->cr);
        return;
    }
    CR_RUN(&tl->cr);
}
