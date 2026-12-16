/**
 * @file test_case17.c
 * @brief Tests for Case 17: High-Speed Counter
 * @requirement mapping: Case_Requirements.md -> Section #17
 */

#include "test_common.h"
#include "../examples/case17_high_speed_counter.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("17", (HighSpeedCounter_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    HighSpeedCounter_t *inst = (HighSpeedCounter_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Counting — Length = Pulses * Scale */
            inst->In.Pulses = 500;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_REAL(inst->Out.Length, 50.0f, 0.1f, "500 pulses: Length 50mm");
            ASSERT_BOOL(inst->Out.Stopper, false, "500 pulses: Stopper off");
            /* Test 3: Target reached → Stopper on */
            inst->In.Pulses = 1000;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_REAL(inst->Out.Length, 100.0f, 0.1f, "1000 pulses: Length 100mm");
            ASSERT_BOOL(inst->Out.Stopper, true, "1000 pulses: Stopper on");
            /* Test 4: Reset → Pulses = 0 */
            inst->In.Reset = true;
            g_test_step = 3;
            break;
        case 3:
            ASSERT_INT(inst->In.Pulses, 0, "Reset: Pulses 0");
            ASSERT_REAL(inst->Out.Length, 0.0f, 0.01f, "Reset: Length 0");
            ASSERT_BOOL(inst->Out.Stopper, false, "Reset: Stopper off");
            /* Test 5: Counting after reset */
            inst->In.Reset = false;
            inst->In.Pulses = 200;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_REAL(inst->Out.Length, 20.0f, 0.1f, "After reset: Length 20mm");
            ASSERT_BOOL(inst->Out.Stopper, false, "After reset: Stopper off");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case17_high_speed_counter(void) {
    HighSpeedCounter_t inst;
    case17_high_speed_counter_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_REAL(inst.Out.Length, 0.0f, 0.01f, "Initial: Length 0");
    ASSERT_BOOL(inst.Out.Stopper, false, "Initial: Stopper off");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case17_high_speed_counter_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


