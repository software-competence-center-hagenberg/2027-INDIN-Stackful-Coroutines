/**
 * @file cr.c
 * @brief Coroutine library implementation
 *
 * The _cyclic function in each _cr.c file is the scheduler coroutine.
 * It calls cr_start(), which runs the scan loop:
 *
 *   while (!stop) {
 *       scan(cr);             // safety guard; false holds the task
 *       sp_co_go(pool, task);  // one task slice when safe
 *       on_scan(cr);          // observe even a blocked safety scan
 *   }
 *
 * The test harness calls sp_co_start(pool, cyclic_coroutine) ONCE.
 * The scan loop runs inside sp_co_start. The alloca-based stack
 * frames stay alive for the duration.
 *
 * This matches the Trumpf pattern:
 *   - CoInit + CoStart  →  cr_setup (in _init)
 *   - _CYCLIC { CoYield(co1) }  →  _cyclic { cr_start(&inst->cr) }
 *   - Sequence() { while(!cond) CoYield(0); }  →  task { cr_wait_until }
 */

#include "cr.h"
#include "plc_utils.h"

#ifdef USE_COROUTINE

static void cr_task_entry(void *arg)
{
    cr_t *cr = arg;
    cr->task_func(cr);
}

/* ---------------------------------------------------------------------------
 * cr_start: the scheduler loop (called from the _cyclic coroutine)
 * ----------------------------------------------------------------------- */

void cr_start(cr_t *cr)
{
    if (cr == NULL || !cr->pool) return;

    cr->scan_count = 0;
    const int max_scans = 100000;

    while (!cr->stop) {
        /* Safety checks (from _cr.c, like _CYCLIC safety logic) */
        if (cr->scan && !cr->scan(cr)) {
            /* Drop the interrupted sequence, but keep scanning inputs so
             * the controller can recover without ending the scheduler. */
            if (sp_co_remove(cr->pool, cr->task) != SP_CO_OK) { cr->stop = true; break; }
            cr->task = sp_co_add(cr->pool, cr_task_entry, cr);
            if (!cr->task) { cr->stop = true; break; }
            cr->resume_ready = true;
        } else {
            /* Advance the task one scan. Never overwrite safety outputs
             * with a task slice while its guard is false. */
            sp_co_state_t state;
            if (sp_co_state(cr->task, &state) != SP_CO_OK ||
                state == SP_CO_STATE_DEAD ||
                sp_co_go(cr->pool, cr->task) != SP_CO_OK) {
                cr->stop = true;
                break;
            }
        }

        if (cr->trace_scan) cr->trace_scan(cr);

        /* Test hook: advance mock time, check outputs, signal stop.
         * If no hook is set, run only 1 scan (backward compat). */
        if (cr->on_scan) {
            if (!cr->on_scan(cr)) {
                cr->stop = true;
                break;
            }
        } else {
            break;  /* no hook: single scan */
        }

        cr->scan_count++;

        /* Safety cap: prevent infinite loop if a condition never becomes true */
        if (cr->scan_count >= max_scans) {
            cr->stop = true;
            break;
        }
    }
}

/* ---------------------------------------------------------------------------
 * Public API
 * ----------------------------------------------------------------------- */

void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance)
{
    if (cr == NULL) return;

    memset(cr, 0, sizeof(*cr));

    cr->pool = sp_co_create(3, 32 * 1024);
    if (!cr->pool) { cr->stop = true; return; }

    cr->task_func = coroutine;
    cr->task = sp_co_add(cr->pool, cr_task_entry, cr);
    cr->instance = instance;
    cr->scan = scan;
    cr->stop = cr->task == NULL;
}

void cr_destroy(cr_t *cr)
{
    if (cr == NULL) return;
    if (cr->pool) {
        sp_co_destroy(cr->pool);
        memset(cr, 0, sizeof(*cr));
    }
}

void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void*))
{
    if (cr == NULL || !cr->pool) return;

    /* Add the _cyclic function as the scheduler coroutine.
     * Pass the instance pointer (not cr_t*) so _cyclic gets the right arg. */
    sp_co_handle_t sched = sp_co_add(cr->pool, cyclic_fn, cr->instance);
    if (!sched) return;

    /* Run the scheduler — does not return until the scan loop finishes */
    sp_co_start(cr->pool, sched);
}

#endif /* USE_COROUTINE */
