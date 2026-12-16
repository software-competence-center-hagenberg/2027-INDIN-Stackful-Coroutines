/**
 * @file test_case23.c
 * @brief Tests for Case 23: ASRS Crane Control
 * @requirement mapping: Case_Requirements.md -> Section #23
 */

#include "test_common.h"
#include "../examples/case23_asrs_crane.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("23", (AsrsCrane_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    AsrsCrane_t *inst = (AsrsCrane_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 1: Initial state — X axis moves first */
            g_test_step = 1;
            break;
        case 1:
            ASSERT_REAL(inst->Out.XM, 1.0f, 0.001f, "Initial: X motor = (1-0)*1");
            ASSERT_REAL(inst->Out.YM, 0.0f, 0.001f, "Initial: Y motor off");
            ASSERT_REAL(inst->Out.ZM, 0.0f, 0.001f, "Initial: Z motor off");
            ASSERT_BOOL(inst->Out.Grip, false, "Initial: grip off");
            /* Test 2: X at target → Y axis moves */
            inst->In.X = 1.0f;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_REAL(inst->Out.XM, 0.0f, 0.001f, "X at target: X motor off");
            ASSERT_REAL(inst->Out.YM, 1.0f, 0.001f, "X at target: Y motor = (1-0)*1");
            ASSERT_REAL(inst->Out.ZM, 0.0f, 0.001f, "X at target: Z motor off");
            ASSERT_BOOL(inst->Out.Grip, false, "X at target: grip off");
            /* Test 3: Y at target → Z axis moves */
            inst->In.Y = 1.0f;
            g_test_step = 3;
            break;
        case 3:
            ASSERT_REAL(inst->Out.XM, 0.0f, 0.001f, "Y at target: X motor off");
            ASSERT_REAL(inst->Out.YM, 0.0f, 0.001f, "Y at target: Y motor off");
            ASSERT_REAL(inst->Out.ZM, 1.0f, 0.001f, "Y at target: Z motor = (1-0)*1");
            ASSERT_BOOL(inst->Out.Grip, false, "Y at target: grip off");
            /* Test 4: All axes at target → grip on */
            inst->In.Z = 1.0f;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_REAL(inst->Out.XM, 0.0f, 0.001f, "All at target: X motor off");
            ASSERT_REAL(inst->Out.YM, 0.0f, 0.001f, "All at target: Y motor off");
            ASSERT_REAL(inst->Out.ZM, 0.0f, 0.001f, "All at target: Z motor off");
            ASSERT_BOOL(inst->Out.Grip, true, "All at target: grip on");
            /* Test 5: Proportional control with Kp */
            inst->Param.Kp = 2.0f;
            inst->In.X = 0.5f;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_REAL(inst->Out.XM, 1.0f, 0.001f, "Kp=2: X motor = (1-0.5)*2");
            /* Test 6: Epsilon tolerance — within 0.001 counts as at target */
            inst->Param.Kp = 1.0f;
            inst->In.X = 0.9995f;  /* within epsilon of 1.0 */
            inst->In.Y = 0.0f;     /* Y away from target */
            inst->In.Z = 0.0f;     /* Z away from target */
            g_test_step = 6;
            break;
        case 6:
            ASSERT_REAL(inst->Out.XM, 0.0f, 0.001f, "Epsilon: X treated as at target");
            ASSERT_REAL(inst->Out.YM, 1.0f, 0.001f, "Epsilon: Y axis now moves");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case23_asrs_crane(void) {
    AsrsCrane_t inst;
    case23_asrs_crane_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case23_asrs_crane_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


