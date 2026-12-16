/** @file cr.c
 *  @brief Coroutine-backed cyclic scan scheduler.
 *
 *  The scheduler is the pool's entry coroutine. It checks the scan guard,
 *  resumes the case task for one slice, then calls the observation hook.
 *  @requirement mapping: Case_Requirements.md -> Section 1.3
 */
#include "cr.h"
#ifdef USE_COROUTINE
/* The pool accepts a void * argument; case tasks receive their cr_t context. */
static void cr_task_entry(void *arg) {
    cr_t *cr = (cr_t *)arg;
    if (cr && cr->task_func) cr->task_func(cr);
}
void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance) {
    if (!cr) return;
    /* A fresh context starts with no stop request, hook, or completed scans. */
    memset(cr, 0, sizeof(*cr));
    cr->instance = instance;
    cr->scan = scan;
    cr->task_func = coroutine;
    /* Reserve room for the task and scheduler in one persistent pool. */
    cr->pool = sp_co_create(3, 32u * 1024u);
    /* Setup errors leave stop set so the scheduler cannot run a partial task. */
    if (!cr->pool) { cr->stop = true; return; }
    cr->task = sp_co_add(cr->pool, cr_task_entry, cr);
    if (!cr->task) cr->stop = true;
}
void cr_start(cr_t *cr) {
    if (!cr) return;
    while (!cr->stop && cr->scan_count < 100000u) {
        /* A false guard prevents this scan's task slice from running. */
        if (cr->scan && !cr->scan(cr)) {
            if (cr->trace_scan) cr->trace_scan(cr);
            cr->stop = true;
            break;
        }
        sp_co_state_t state;
        /* A completed task cannot be resumed; sp_co_go returns on its yield. */
        if (sp_co_state(cr->task, &state) != SP_CO_OK || state == SP_CO_STATE_DEAD ||
            sp_co_go(cr->pool, cr->task) != SP_CO_OK) { cr->stop = true; break; }
        ++cr->scan_count;
        if (cr->trace_scan) cr->trace_scan(cr);
        /* The hook can inspect outputs, advance inputs, or end the run. */
        if (cr->on_scan && !cr->on_scan(cr)) cr->stop = true;
    }
}
/* Adapt the scheduler body to the pool's entry-point signature. */
static void cr_scheduler_entry(void *arg) { cr_start((cr_t *)arg); }
void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void *)) {
    /* Coroutine cases run through their task; cyclic_fn serves the fallback API. */
    (void)cyclic_fn;
    if (!cr || !cr->pool || !cr->task || cr->stop) return;
    /* Starting this entry runs the scan loop before returning to the caller. */
    sp_co_handle_t scheduler = sp_co_add(cr->pool, cr_scheduler_entry, cr);
    if (!scheduler || sp_co_start(cr->pool, scheduler) != SP_CO_OK) cr->stop = true;
}
void cr_destroy(cr_t *cr) {
    if (!cr) return;
    /* Pool destruction also releases its task and scheduler coroutines. */
    if (cr->pool) sp_co_destroy(cr->pool);
    memset(cr, 0, sizeof(*cr));
}
void *cr_inst(cr_t *cr) { return cr ? cr->instance : NULL; }
#endif
