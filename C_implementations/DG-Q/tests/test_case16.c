/**
 * @file test_case16.c
 * @brief Tests for Case 16: Oil Separator
 * @requirement mapping: Case_Requirements.md -> Section #16
 */

#include "test_common.h"
#include "../examples/case16_oil_separator.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("16", (OilSeparator_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    OilSeparator_t *inst = (OilSeparator_t *)cr_inst(cr);

    switch (g_test_step) {
        case 0:
            /* Test 2: Start ramp — Freq increases over time */
            inst->In.Start = true;
            advance_mock_time(100);
            g_test_step = 1;
            break;
        case 1:
            ASSERT_REAL(inst->Out.Freq, 0.0f, 1.0f, "Ramp start: Freq ~0");
            /* Advance 30s → Freq should be ~50% */
            advance_mock_time(30000);
            g_test_step = 2;
            break;
        case 2:
            ASSERT_REAL(inst->Out.Freq, 50.0f, 1.0f, "Ramp 30s: Freq ~50%");
            /* Advance to 60s → Freq should be 100% */
            advance_mock_time(30000);
            g_test_step = 3;
            break;
        case 3:
            ASSERT_REAL(inst->Out.Freq, 100.0f, 1.0f, "Ramp 60s: Freq 100%");
            /* Test 3: Valve opens when Speed >= Target - 50 */
            inst->In.Speed = 2950.0f;
            advance_mock_time(100);
            g_test_step = 4;
            break;
        case 4:
            ASSERT_BOOL(inst->Out.Valve, true, "Speed 2950: Valve on");
            /* Test 4: Valve closes when Speed < Target - 50 */
            inst->In.Speed = 2900.0f;
            advance_mock_time(100);
            g_test_step = 5;
            break;
        case 5:
            ASSERT_BOOL(inst->Out.Valve, false, "Speed 2900: Valve off");
            /* Test 5: Vibration trip */
            inst->In.Vib = 15.0f;
            advance_mock_time(100);
            g_test_step = 6;
            break;
        case 6:
            ASSERT_REAL(inst->Out.Freq, 0.0f, 0.01f, "Trip: Freq 0");
            ASSERT_BOOL(inst->Out.Valve, false, "Trip: Valve off");
            /* Test 6: Recovery after trip */
            inst->In.Vib = 0.0f;
            inst->In.Start = true;
            advance_mock_time(100);
            g_test_step = 7;
            break;
        case 7:
            ASSERT_REAL(inst->Out.Freq, 0.0f, 1.0f, "Recovery: Freq restarts from 0");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case16_oil_separator(void) {
    OilSeparator_t inst;
    case16_oil_separator_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_REAL(inst.Out.Freq, 0.0f, 0.01f, "Initial: Freq 0");
    ASSERT_BOOL(inst.Out.Valve, false, "Initial: Valve off");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case16_oil_separator_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


