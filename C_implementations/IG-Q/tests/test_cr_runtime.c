/**
 * @file test_cr_runtime.c
 * @brief Retained stacks, changing wait inputs, instance isolation and time wrap
 */
#include "cr_common.h"
#include "../common/cr.h"
#include "../common/plc_utils.h"
#include <stdlib.h>

typedef struct {
    cr_t cr;
    bool ready;
    int value;
} RuntimeProbe;

static void probe_task(cr_t *cr)
{
    RuntimeProbe *probe = cr_inst(cr);
    int local = 7;
    cr_wait_until(cr, probe->ready);
    probe->value = ++local;
    sp_co_yield(cr->pool);
    probe->value = ++local;
    cr_wait_until(cr, false);
}

static void timer_task(cr_t *cr)
{
    RuntimeProbe *probe = cr_inst(cr);
    cr_wait_ms(cr, 10);
    probe->value = 1;
    cr_wait_until(cr, false);
}

static void run_on_another_frame(cr_t *cr)
{
    volatile unsigned char scratch[4096];
    scratch[0] = 17;
    scratch[sizeof(scratch) - 1] = 23;
    cr_run(cr);
    if (scratch[0] != 17 || scratch[sizeof(scratch) - 1] != 23) abort();
}

bool cr_test_runtime(void)
{
    RuntimeProbe a = {0}, b = {0};
    cr_setup(&a.cr, probe_task, &a);
    cr_setup(&b.cr, probe_task, &b);
    ASSERT_BOOL(a.cr.initialized && b.cr.initialized, true, "Runtime allocation");
    cr_run(&a.cr);
    cr_run(&b.cr);
    a.ready = true;
    run_on_another_frame(&a.cr);
    ASSERT_INT(a.value, 8, "Wait condition is re-evaluated after input changes");
    ASSERT_INT(b.value, 0, "Other instance remains suspended");
    run_on_another_frame(&b.cr);
    cr_run(&a.cr);
    ASSERT_INT(a.value, 9, "Stack local survives scan return and caller stack changes");

    cr_reset(&a.cr);
    a.ready = false;
    a.value = 0;
    cr_run(&a.cr);
    a.ready = true;
    cr_run(&a.cr);
    ASSERT_INT(a.value, 8, "Reset starts a fresh sequence");
    ASSERT_INT(sp_co_pool_count(a.cr.pool), 3, "Reset retains only driver and two instance tasks");
    cr_destroy(&a.cr);
    cr_destroy(&b.cr);

    set_time_provider(mock_time_provider);
    set_mock_time(UINT32_MAX - 5u);
    cr_setup(&a.cr, timer_task, &a);
    a.value = 0;
    cr_run(&a.cr);
    advance_mock_time(9u);
    cr_run(&a.cr);
    ASSERT_INT(a.value, 0, "Wrapped timer stays pending before the deadline");
    advance_mock_time(1u);
    cr_run(&a.cr);
    ASSERT_INT(a.value, 1, "Wrapped timer completes at the exact deadline");
    cr_destroy(&a.cr);
    return true;
}
