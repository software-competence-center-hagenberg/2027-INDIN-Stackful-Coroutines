/**
 * @file cr.c
 * @brief Scan wrapper for the original, single-use sp_coroutine backend.
 *
 * The host runs its complete scan sequence inside cr_execute(). Returning
 * from _cyclic does not leave sp_co_start, so suspended task frames remain
 * valid without fibers, heap stacks, or changes to the case implementations.
 */
#include "cr.h"

typedef struct {
    sp_co_pool_handle_t pool;
    sp_co_handle_t driver;
    sp_co_result_t result;
} cr_session_t;

#ifdef _MSC_VER
static __declspec(thread) cr_session_t *active_session;
#else
static _Thread_local cr_session_t *active_session;
#endif

static void record_error(sp_co_result_t result)
{
    if (active_session && active_session->result == SP_CO_OK)
        active_session->result = result;
}

sp_co_result_t cr_execute(sp_co_func_t body, void *arg, size_t max_tasks)
{
    if (!body || !max_tasks || max_tasks > 16) return SP_CO_ERR_INVALID;
    if (active_session) return SP_CO_ERR_STATE;

    cr_session_t session = {0};
    session.pool = sp_co_create(max_tasks + 1, 32u * 1024u);
    if (!session.pool) return SP_CO_ERR_STATE;
    session.driver = sp_co_add(session.pool, body, arg);
    if (!session.driver) {
        sp_co_destroy(session.pool);
        return SP_CO_ERR_STATE;
    }

    active_session = &session;
    record_error(sp_co_start(session.pool, session.driver));
    active_session = NULL;
    sp_co_result_t cleanup = sp_co_destroy(session.pool);
    return session.result == SP_CO_OK ? cleanup : session.result;
}

static void cr_task_entry(void *arg)
{
    cr_t *cr = arg;
    /* Keep this instance's slot reserved even when its task returns. The
     * backend may reuse DEAD slots for another instance. Restart a completed
     * task on the next scan instead, preserving the original scan behavior.
     */
    for (;;) {
        cr->task_func(cr);
        sp_co_yield(cr->pool);
    }
}

/* Only the session's driver may resume an instance. Tasks yield back to
 * this driver while the surrounding test/host code performs the next scan.
 */
static bool in_session(const cr_t *cr)
{
    return active_session && cr && cr->pool == active_session->pool &&
           sp_co_current(cr->pool) == active_session->driver;
}

void cr_run(cr_t *cr)
{
    if (!in_session(cr) || !cr->initialized) {
        record_error(SP_CO_ERR_STATE);
        return;
    }
    sp_co_state_t state;
    sp_co_result_t result = sp_co_state(cr->task, &state);
    if (result != SP_CO_OK) { record_error(result); return; }
    if (state == SP_CO_STATE_DEAD) cr_reset(cr);
    if (cr->initialized) record_error(sp_co_go(cr->pool, cr->task));
}

void cr_setup(cr_t *cr, void (*coroutine)(cr_t *), void *instance)
{
    if (!cr) { record_error(SP_CO_ERR_INVALID); return; }
    /* Destroy an existing task before reinitializing a live instance. */
    memset(cr, 0, sizeof(*cr));
    if (!active_session || !coroutine ||
        sp_co_current(active_session->pool) != active_session->driver) {
        record_error(SP_CO_ERR_STATE);
        return;
    }
    cr->pool = active_session->pool;
    cr->driver = active_session->driver;
    cr->instance = instance;
    cr->task_func = coroutine;
    cr->task = sp_co_add(cr->pool, cr_task_entry, cr);
    cr->initialized = cr->task != NULL;
    if (!cr->initialized) record_error(SP_CO_ERR_STATE);
}

void cr_reset(cr_t *cr)
{
    if (!in_session(cr) || !cr->initialized) {
        record_error(SP_CO_ERR_STATE);
        return;
    }
    sp_co_result_t result = sp_co_remove(cr->pool, cr->task);
    if (result != SP_CO_OK) { record_error(result); return; }
    cr->task = sp_co_add(cr->pool, cr_task_entry, cr);
    cr->initialized = cr->task != NULL;
    if (!cr->initialized) record_error(SP_CO_ERR_STATE);
}

void cr_destroy(cr_t *cr)
{
    if (!cr) return;
    if (cr->task) {
        if (!in_session(cr)) { record_error(SP_CO_ERR_STATE); return; }
        sp_co_result_t result = sp_co_remove(cr->pool, cr->task);
        if (result != SP_CO_OK) { record_error(result); return; }
    }
    /* The session owns the pool; destroying one instance releases its task. */
    memset(cr, 0, sizeof(*cr));
}
