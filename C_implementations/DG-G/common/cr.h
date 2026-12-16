/** @file cr.h
 *  @brief Shared scan context for coroutine and step-chain PLC examples.
 *
 *  Define USE_COROUTINE to run a suspended task one slice per scan. Without it,
 *  the same interface calls a conventional cyclic function on each scan.
 *  @requirement mapping: Case_Requirements.md -> Section 1.3
 */
#ifndef CR_H
#define CR_H
#include "plc_types.h"
#include "plc_utils.h"
#include <stddef.h>
#include <string.h>
typedef struct cr_s cr_t;
/* A false callback result requests a stop. The two build modes call them in
 * different orders, documented at cr_run_scheduler below.
 */
typedef bool (*cr_scan_fn)(cr_t *cr);
typedef bool (*cr_on_scan_fn)(cr_t *cr);
#ifdef USE_COROUTINE
#include "sp_coroutine.h"
struct cr_s {
    /* The pool owns the task and scheduler; task is resumed once per scan. */
    sp_co_pool_handle_t pool;
    sp_co_handle_t task;
    /* Caller-owned case state, available through cr_inst(). */
    void *instance;
    /* scan is a pre-task guard; on_scan observes the completed task slice. */
    cr_scan_fn scan;
    cr_on_scan_fn on_scan;
    void (*trace_scan)(cr_t *);
    /* stop is sticky until setup/destroy; the count caps runaway runs. */
    bool stop;
    size_t scan_count;
    void (*task_func)(cr_t *);
};
/* Clear the context, create its pool and task, and bind the case instance.
 * The task is not run yet. Allocation failure sets stop; call cr_destroy()
 * to release a pool even if task creation failed.
 */
void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance);
/* Internal scheduler body: scan -> task slice -> on_scan. It stops on a false
 * callback, a finished/failed task, or the 100000-scan safety limit.
 */
void cr_start(cr_t *cr);
/* Add and start the scheduler. This call runs the scan loop until it stops;
 * cyclic_fn is ignored in this build and exists for the fallback API.
 */
void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void *));
/* Release the pool and clear all handles and state. */
void cr_destroy(cr_t *cr);
/* Return the bound case instance, or NULL for a NULL context. */
void *cr_inst(cr_t *cr);
/* Yield before testing cond, even when already true. Each unsuccessful test
 * yields again; cond is re-evaluated after the next task resume.
 */
#define cr_wait_until(cr, cond) do { \
    sp_co_yield((cr)->pool); \
    while (!(cond)) sp_co_yield((cr)->pool); \
} while (0)
/* Capture start and duration once in milliseconds, then use the same
 * wraparound-safe elapsed-time check after each task resume.
 */
#define cr_wait_ms(cr, ms) do { \
    plc_time_t cr_wait_start_ = get_current_time(); \
    plc_time_t cr_wait_duration_ = (ms); \
    cr_wait_until((cr), plc_timer_expired(cr_wait_start_, cr_wait_duration_)); \
} while (0)
#else
/* Step-chain builds keep the same context and API without a coroutine pool. */
struct cr_s {
    void *instance;
    /* scan is stored for API compatibility; this scheduler does not call it. */
    cr_scan_fn scan;
    /* The test hook runs before each cyclic function call in this mode. */
    cr_on_scan_fn on_scan;
    void (*trace_scan)(cr_t *);
    bool stop;
    size_t scan_count;
};
static inline void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), cr_scan_fn scan, void *instance) {
    (void)coroutine;
    if (!cr) return;
    memset(cr, 0, sizeof(*cr));
    cr->scan = scan;
    cr->instance = instance;
}
/* The fallback has no coroutine task to start. */
static inline void cr_start(cr_t *cr) { (void)cr; }
/* Run on_scan -> cyclic_fn, passing the bound instance to cyclic_fn. A false
 * on_scan result, stop flag, or 100000 completed scans ends the loop.
 */
static inline void cr_run_scheduler(cr_t *cr, void (*cyclic_fn)(void *)) {
    if (!cr || !cyclic_fn) return;
    while (!cr->stop && cr->scan_count < 100000u) {
        if (cr->on_scan && !cr->on_scan(cr)) { cr->stop = true; break; }
        cyclic_fn(cr->instance);
        if (cr->trace_scan) cr->trace_scan(cr);
        ++cr->scan_count;
    }
}
static inline void cr_destroy(cr_t *cr) { if (cr) memset(cr, 0, sizeof(*cr)); }
static inline void *cr_inst(cr_t *cr) { return cr ? cr->instance : NULL; }
/* Waits are inert here; the step-chain state machine owns its timing. Neither
 * cond nor ms is evaluated in this build.
 */
#define cr_wait_until(cr, cond) ((void)(cr))
#define cr_wait_ms(cr, ms) ((void)(cr))
#endif
#endif
