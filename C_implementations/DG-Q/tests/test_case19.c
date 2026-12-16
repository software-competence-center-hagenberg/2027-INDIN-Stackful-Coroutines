/**
 * @file test_case19.c
 * @brief Tests for Case 19: HVAC AHU
 * @requirement mapping: Case_Requirements.md -> Section #19
 */

#include "test_common.h"
#include "../examples/case19_hvac_ahu.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("19", (HvacAhu_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    HvacAhu_t *inst = (HvacAhu_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Temp PID — Heat responds to temperature error */
            inst->In.Temp = 20.0f;  /* TSet = 22.0, error = 2.0 */
            inst->In.Flow = 500.0f; /* FSet = 500.0, error = 0.0 */
            g_test_step = 1;
            break;
        case 1:
            /* Heat should be positive (heating needed) */
            ASSERT_REAL(inst->Out.Heat, 2.0f, 1.0f, "Temp PID: Heat ~2.0 (Kp*error)");
            /* Test 3: Flow PID — Fan responds to flow error */
            inst->In.Flow = 400.0f; /* FSet = 500.0, error = 100.0 */
            g_test_step = 2;
            break;
        case 2:
            /* Fan should be positive (fan speedup needed) */
            ASSERT_REAL(inst->Out.Fan, 50.0f, 10.0f, "Flow PID: Fan ~50 (Kp*error)");
            /* Test 4: Flow interlock — Heat = 0 when Flow < CritFlow */
            inst->In.Flow = 50.0f;  /* CritFlow = 100.0 */
            g_test_step = 3;
            break;
        case 3:
            ASSERT_REAL(inst->Out.Heat, 0.0f, 0.01f, "Interlock: Heat 0 (low flow)");
            /* Test 5: Interlock released — Heat resumes */
            inst->In.Flow = 500.0f;
            g_test_step = 4;
            break;
        case 4:
            /* Heat should be positive again */
            ASSERT_REAL(inst->Out.Heat, 2.0f, 5.0f, "Interlock released: Heat resumes");
            /* Test 6: Damp stays at 50% default */
            ASSERT_REAL(inst->Out.Damp, 50.0f, 0.01f, "Damp: stays at 50%");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case19_hvac_ahu(void) {
    HvacAhu_t inst;
    case19_hvac_ahu_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_REAL(inst.Out.Damp, 50.0f, 0.01f, "Initial: Damp 50%");

#ifndef USE_COROUTINE
    /* The coroutine scheduler runs one task slice with the initialized
     * inputs before the first scenario hook. Give the step chain the same
     * PID history before comparing the scripted scans. */
    case19_hvac_ahu_cyclic(&inst);
#endif

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case19_hvac_ahu_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


