/** @file test_cr_session.c
 *  @brief Session lifetime, bounded allocation and completed task restart.
 */
#include "cr_common.h"
#include "../common/cr.h"

typedef struct {
    cr_t cr;
    int calls;
} SessionProbe;

static void completed_task(cr_t *cr)
{
    SessionProbe *probe = cr_inst(cr);
    ++probe->calls;
}

static void empty_session(void *arg) { (void)arg; }

static void lifecycle_body(void *arg)
{
    bool *passed = arg;
    SessionProbe probe = {0};
    if (cr_execute(empty_session, NULL, 1) != SP_CO_ERR_STATE) return;
    cr_setup(&probe.cr, completed_task, &probe);
    if (!probe.cr.initialized) return;
    for (int i = 0; i < 100; ++i) {
        cr_run(&probe.cr);
        if (probe.calls != i + 1 || sp_co_pool_count(probe.cr.pool) != 2) return;
    }
    /* A completed instance still owns its slot when another is initialized. */
    SessionProbe other = {0};
    cr_setup(&other.cr, completed_task, &other);
    if (!other.cr.initialized || probe.cr.task == other.cr.task) return;
    cr_run(&other.cr);
    if (other.calls != 1 || probe.calls != 100) return;
    cr_run(&probe.cr);
    if (probe.calls != 101 || other.calls != 1) return;
    cr_destroy(&probe.cr);
    cr_run(&other.cr);
    if (other.calls != 2) return;
    cr_destroy(&other.cr);
    cr_destroy(&probe.cr); /* Cleanup is idempotent. */
    cr_setup(&probe.cr, completed_task, &probe);
    cr_run(&probe.cr);
    *passed = probe.calls == 102;
    cr_destroy(&probe.cr);
}

static void exhausted_body(void *arg)
{
    bool *passed = arg;
    SessionProbe first = {0}, second = {0};
    cr_setup(&first.cr, completed_task, &first);
    cr_setup(&second.cr, completed_task, &second);
    cr_run(&first.cr);
    *passed = first.cr.initialized && !second.cr.initialized && first.calls == 1;
    cr_destroy(&first.cr);
    cr_destroy(&second.cr);
}

bool cr_test_session(void)
{
    SessionProbe outside = {0};
    cr_setup(&outside.cr, completed_task, &outside);
    ASSERT_BOOL(outside.cr.initialized, false, "Setup requires an active session");
    ASSERT_INT(cr_execute(NULL, NULL, 1), SP_CO_ERR_INVALID, "Null session body");
    ASSERT_INT(cr_execute(empty_session, NULL, 0), SP_CO_ERR_INVALID, "Zero capacity");
    ASSERT_INT(cr_execute(empty_session, NULL, 17), SP_CO_ERR_INVALID, "Capacity limit");
    bool passed = false;
    ASSERT_INT(cr_execute(exhausted_body, &passed, 1), SP_CO_ERR_STATE,
               "Allocation failure reaches the host");
    ASSERT_BOOL(passed, true, "Exhaustion preserves the existing instance");
    for (int i = 0; i < 2; ++i) {
        passed = false;
        ASSERT_INT(cr_execute(lifecycle_body, &passed, 2), SP_CO_OK,
                   "Fresh sessions work after earlier sessions finish");
        ASSERT_BOOL(passed, true, "Completed task restart and repeated slot reuse");
    }
    printf("  [PASS] Coroutine session lifecycle\n");
    return true;
}
