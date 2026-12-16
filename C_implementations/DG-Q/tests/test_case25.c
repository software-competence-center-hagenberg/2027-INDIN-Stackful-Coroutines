/**
 * @file test_case25.c
 * @brief Tests for Case 25: Wind Turbine Control
 * @requirement mapping: Case_Requirements.md -> Section #25
 */

#include "test_common.h"
#include "../examples/case25_wind_turbine.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("25", (WindTurbine_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    WindTurbine_t *inst = (WindTurbine_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Yaw control — wind direction offset */
            inst->In.WindSpd = 5.0f;   /* below rated */
            inst->In.WindDir = 10.0f;
            inst->In.YawPos = 0.0f;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_REAL(inst->Out.Yaw, 5.0f, 0.001f, "Yaw: (10-0)*0.5");
            ASSERT_REAL(inst->Out.Pitch, 0.0f, 0.001f, "Yaw: pitch 0 (below rated)");
            ASSERT_BOOL(inst->Out.Brake, false, "Yaw: brake off");
            /* Test 3: At rated speed → pitch starts increasing */
            inst->In.WindSpd = 12.0f;  /* exactly rated */
            g_test_step = 2;
            break;
        case 2:
            ASSERT_REAL(inst->Out.Pitch, 0.0f, 0.001f, "Rated: pitch 0 at rated speed");
            /* Test 4: Mid-range → pitch proportional */
            inst->In.WindSpd = 18.5f;  /* (18.5-12)/(25-12) = 0.5 → 45 deg */
            g_test_step = 3;
            break;
        case 3:
            ASSERT_REAL(inst->Out.Pitch, 45.0f, 0.001f, "Mid: pitch 45 deg");
            ASSERT_BOOL(inst->Out.Brake, false, "Mid: brake off");
            /* Test 5: Near storm limit → pitch near 90 */
            inst->In.WindSpd = 24.0f;  /* (24-12)/(25-12) = 0.923 → 83.08 deg */
            g_test_step = 4;
            break;
        case 4:
            ASSERT_REAL(inst->Out.Pitch, 83.077f, 0.01f, "Near storm: pitch ~83 deg");
            /* Test 6: Storm → pitch 90, brake on, yaw 0 */
            inst->In.WindSpd = 30.0f;  /* above storm limit */
            inst->In.WindDir = 50.0f;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_REAL(inst->Out.Pitch, 90.0f, 0.001f, "Storm: pitch 90");
            ASSERT_BOOL(inst->Out.Brake, true, "Storm: brake on");
            ASSERT_REAL(inst->Out.Yaw, 0.0f, 0.001f, "Storm: yaw 0");
            /* Test 7: Storm clears → normal control resumes */
            inst->In.WindSpd = 8.0f;
            inst->In.WindDir = 20.0f;
            inst->In.YawPos = 10.0f;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_REAL(inst->Out.Yaw, 5.0f, 0.001f, "Cleared: yaw (20-10)*0.5");
            ASSERT_REAL(inst->Out.Pitch, 0.0f, 0.001f, "Cleared: pitch 0");
            ASSERT_BOOL(inst->Out.Brake, false, "Cleared: brake off");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case25_wind_turbine(void) {
    WindTurbine_t inst;
    case25_wind_turbine_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");
    ASSERT_REAL(inst.Out.Yaw, 0.0f, 0.001f, "Initial: yaw 0");
    ASSERT_REAL(inst.Out.Pitch, 0.0f, 0.001f, "Initial: pitch 0");
    ASSERT_BOOL(inst.Out.Brake, false, "Initial: brake off");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case25_wind_turbine_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


