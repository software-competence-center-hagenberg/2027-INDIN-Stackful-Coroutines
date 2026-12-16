/**
 * @file cr.h
 * @brief Coroutine library for PLC cyclic execution
 *
 * Embed a <code>cr_t cr;</code> in each instance struct for an independent
 * task. Run initialization and all scans inside cr_execute(), which keeps
 * the original backend's stack frames alive until the session finishes.
 *
 * Usage:
 *   1. Add  <code>cr_t cr;</code>  to your instance struct
 *   2. Write a linear coroutine:  <code>static void my_task(cr_t *cr)</code>
 *   3. Call  <code>cr_setup(&inst->cr, my_task, inst)</code>  in _init()
 *   4. Call  <code>CR_RUN(&inst->cr)</code>  in _cyclic()
 */

#ifndef CR_H
#define CR_H

#include "plc_utils.h"
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * Pool state  —  embed one of these in every instance struct
 * ----------------------------------------------------------------------- */

#ifdef USE_COROUTINE

#include "../third_party/sp_coroutine/sp_coroutine.h"

typedef struct cr_s {
    sp_co_pool_handle_t pool;
    sp_co_handle_t      driver;
    sp_co_handle_t      task;
    void*               instance;
    bool                initialized;
    void              (*task_func)(struct cr_s *);
} cr_t;

/* A session reserves 32 KiB per slot on the calling thread's stack, plus
 * one scheduler slot. Instance handles must not outlive the session.
 * Nested sessions on the same thread are rejected. Up to 16 tasks are allowed.
 * The body owns the scan loop and may call unchanged _init/_cyclic functions.
 * Returns the first wrapper/backend error, or SP_CO_OK after normal completion.
 */
sp_co_result_t cr_execute(sp_co_func_t body, void *arg, size_t max_tasks);

void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), void *instance);
void cr_reset(cr_t *cr);
void cr_run(cr_t *cr);
void cr_destroy(cr_t *cr);

static inline void* cr_inst(cr_t *cr)
{
    return cr->instance;
}

#define CR_RUN(cr)  cr_run(cr)

/* Conditions are evaluated again on every resume, not captured by value. */
#define cr_wait_until(cr, cond) \
    do { while (!(cond)) sp_co_yield((cr)->pool); } while (0)

/* A visible process phase lasts at least one scan, even if its next sensor
 * is already active when the phase is entered. */
#define cr_wait_next(cr, cond) \
    do { sp_co_yield((cr)->pool); cr_wait_until((cr), (cond)); } while (0)

static inline void cr_wait_ms(cr_t *cr, plc_time_t ms)
{
    plc_time_t start = get_current_time();
    while (!plc_timer_expired(start, ms)) sp_co_yield(cr->pool);
}

static inline bool cr_wait_ms_or(cr_t *cr, plc_time_t ms, bool cond)
{
    plc_time_t start = get_current_time();
    while (!plc_timer_expired(start, ms) && !cond) sp_co_yield(cr->pool);
    return !cond;
}

#else

typedef struct {
    void* pool;
    void* driver;
    void* task;
    void* instance;
    bool  initialized;
} cr_t;

static inline void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), void *instance) { (void)cr; (void)coroutine; (void)instance; }
static inline void cr_reset(cr_t *cr) { (void)cr; }
static inline void cr_run(cr_t *cr) { (void)cr; }
static inline void cr_destroy(cr_t *cr) { (void)cr; }
static inline void* cr_inst(cr_t *cr) { return cr ? cr->instance : NULL; }
#define CR_RUN(cr)  cr_run(cr)
static inline void cr_wait_until(cr_t *cr, bool cond) { (void)cr; (void)cond; }
static inline void cr_wait_ms(cr_t *cr, plc_time_t ms) { (void)cr; (void)ms; }
static inline bool cr_wait_ms_or(cr_t *cr, plc_time_t ms, bool cond) { (void)cr; (void)ms; return cond; }

#endif

#endif /* CR_H */
