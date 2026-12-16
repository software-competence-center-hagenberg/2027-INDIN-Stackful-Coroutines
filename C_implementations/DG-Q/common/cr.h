/**
 * @file cr.h
 * @brief Coroutine library for PLC cyclic execution
 *
 * Matches the Trumpf SequenceCtrl_CR pattern:
 *   - _init:  creates pool + task coroutine (like CoInit + CoStart)
 *   - _cyclic: scheduler coroutine — runs the scan loop (like _CYCLIC calling CoYield)
 *   - task:   linear PLC sequence with while(true) + cr_wait_until (like Sequence())
 *
 * The test harness calls sp_co_start ONCE. The _cyclic scheduler runs
 * the scan loop inside sp_co_start. The test controls the loop via
 * the on_scan hook (advances mock time, checks outputs, sets stop).
 *
 * Usage (in _cr.c file):
 *   1. Write the task:  <code>static void my_task(cr_t *cr)</code>
 *      Natural linear style with while(true) + cr_wait_until.
 *   2. Write _init:     <code>void my_init(Inst_t *inst)</code>
 *      Calls cr_setup(&inst->cr, my_task, inst).
 *   3. Write _cyclic:   <code>void my_cyclic(Inst_t *inst)</code>
 *      Calls cr_start(&inst->cr) — this is the scheduler entry point.
 *      The test harness calls sp_co_start(pool, cyclic_coroutine).
 */

#ifndef CR_H
#define CR_H

#include "plc_utils.h"
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

/* Shared typedefs (independent of the coroutine backend). */
typedef struct cr_s cr_t;

/* Safety scan: called by the scheduler each scan iteration (before task).
 * Returns true to run the task, false to hold safe outputs and restart the
 * sequence once the interlock clears. The observation hook still runs. */
typedef bool (*cr_scan_fn)(cr_t *cr);

/* Test hook: called by the scheduler each scan iteration (after task).
 * The test uses this to advance mock time, check outputs, and
 * signal when to stop. Returns true to continue, false to stop. */
typedef bool (*cr_on_scan_fn)(cr_t *cr);

#ifdef USE_COROUTINE

#include "../third_party/sp_coroutine/sp_coroutine.h"

struct cr_s {
    sp_co_pool_handle_t pool;
    sp_co_handle_t      task;
    void*               instance;
    cr_scan_fn          scan;     /* safety checks (from _cr.c) */
    cr_on_scan_fn       on_scan;  /* test hook (from test) */
    void              (*trace_scan)(cr_t *); /* optional post-scan observer */
    bool                stop;
    int                 scan_count;
    void              (*task_func)(cr_t *);
    bool                resume_ready; /* first wait after an interlock restart */
};

/* Called in _init: creates pool + task coroutine */
void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance);

/* Called in _cyclic: runs the scheduler loop (scan loop).
 * This is the scheduler coroutine body. The test harness calls
 * sp_co_start(pool, cyclic_coroutine) where cyclic_coroutine
 * calls cr_start. */
void cr_start(cr_t *cr);

/* Destroy pool (called after sp_co_start returns) */
void cr_destroy(cr_t *cr);

/*
 * Start the scheduler: the test harness calls this instead of sp_co_start.
 * It adds a wrapper coroutine that calls cyclic_fn(instance) and calls sp_co_start.
 * cyclic_fn is the _cyclic function (takes instance pointer).
 */
void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void*));

static inline void* cr_inst(cr_t *cr)
{
    return cr->instance;
}

/* Wait helpers — yield until condition is true.
 * These are MACROS so the condition is re-evaluated each iteration
 * (matching the Trumpf pattern: while(!cond) { CoYield(0); }).
 * A plain function would evaluate cond once and spin forever.
 * Yield before each phase check. After an interlock restart, the first wait
 * checks immediately so recovery does not insert an extra idle scan. */
#define cr_wait_until(cr, cond) \
    do { \
        if ((cr)->resume_ready) (cr)->resume_ready = false; \
        else sp_co_yield((cr)->pool); \
        while (!(cond)) sp_co_yield((cr)->pool); \
    } while (0)

#define cr_wait_ms(cr, ms) \
    do { \
        plc_time_t _cr_start = get_current_time(); \
        sp_co_yield((cr)->pool); \
        while (!plc_timer_expired(_cr_start, (ms))) sp_co_yield((cr)->pool); \
    } while (0)

#else

/* Step-chain build: cr_t is a minimal stand-in so the shared test files
 * (which drive the controller through cr_run_scheduler + on_scan) compile
 * and run unchanged. The step-chain _cyclic function is fully self-contained
 * (reads In.*, writes Out.*), so cr_run_scheduler simply calls it in a loop,
 * advancing mock time via the on_scan hook between scans. All helpers are
 * defined inline here so the step-chain build needs no cr.c / sp_coroutine. */
struct cr_s {
    void*         instance;
    cr_scan_fn    scan;
    cr_on_scan_fn on_scan;
    void (*trace_scan)(cr_t *);
    bool          stop;
    int           scan_count;
};

static inline void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance)
{
    (void)coroutine;
    if (!cr) return;
    cr->instance = instance;
    cr->scan = scan;
    cr->on_scan = NULL;
    cr->trace_scan = NULL;
    cr->stop = false;
    cr->scan_count = 0;
}

static inline void cr_start(cr_t *cr) { (void)cr; }

static inline void cr_destroy(cr_t *cr) { (void)cr; }

static inline void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void*))
{
    if (cr == NULL || !cr->instance || !cyclic_fn) return;

    cr->scan_count = 0;
    const int max_scans = 100000;

    while (!cr->stop) {
        /* Test hook first: advance mock time, set inputs, check outputs,
         * signal stop. Running it before the scan mirrors the coroutine
         * build, where the task yields on its first cr_wait_until before
         * doing any work, so the test's inputs are already in place. */
        if (cr->on_scan) {
            if (!cr->on_scan(cr)) break;
        } else {
            cyclic_fn(cr->instance);
            if (cr->trace_scan) cr->trace_scan(cr);
            break;  /* no hook: single scan */
        }

        /* One PLC scan: run the self-contained step-chain controller. */
        cyclic_fn(cr->instance);
        if (cr->trace_scan) cr->trace_scan(cr);

        cr->scan_count++;
        if (cr->scan_count >= max_scans) { cr->stop = true; break; }
    }
}

static inline void* cr_inst(cr_t *cr)
{
    return cr ? cr->instance : NULL;
}

/* Step-chain build: the wait helpers are no-ops — the step-chain _cyclic
 * re-reads its inputs each scan, so no explicit yield is needed. */
static inline void cr_wait_until(cr_t *cr, bool cond) { (void)cr; (void)cond; }
static inline void cr_wait_ms(cr_t *cr, plc_time_t ms) { (void)cr; (void)ms; }

#endif

#endif /* CR_H */
