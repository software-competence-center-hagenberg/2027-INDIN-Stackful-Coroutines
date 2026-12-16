/**
 * @file test_case14.c
 * @brief Tests for Case 14: Redundant Pump Control
 * @requirement mapping: Case_Requirements.md -> Section #14
 */

#include "test_common.h"
#include "../examples/case14_redundant_pump.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("14", (RedundantPump_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    RedundantPump_t *inst = (RedundantPump_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 1: Initial state — no pump needed (Press >= Threshold) */
            inst->In.Press = 3.0f;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_BOOL(inst->Out.P1, false, "Initial: P1 off");
            ASSERT_BOOL(inst->Out.P2, false, "Initial: P2 off");
            ASSERT_INT(inst->S.LeadPump, 1, "Initial: LeadPump 1");
            /* Test 2: Pump needed, LeadPump=1, no faults */
            inst->In.Press = 1.0f;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_BOOL(inst->Out.P1, true, "NeedPump: P1 on");
            ASSERT_BOOL(inst->Out.P2, false, "NeedPump: P2 off");
            /* Test 3: P1 fault, LeadPump=1 → P2 takes over */
            inst->In.P1_Fault = true;
            g_test_step = 3;
            break;
        case 3:
            ASSERT_BOOL(inst->Out.P1, false, "P1 fault: P1 off");
            ASSERT_BOOL(inst->Out.P2, true, "P1 fault: P2 on");
            /* Test 4: Both faults → both off */
            inst->In.P2_Fault = true;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_BOOL(inst->Out.P1, false, "Both faults: P1 off");
            ASSERT_BOOL(inst->Out.P2, false, "Both faults: P2 off");
            /* Test 5: No pump needed → both off, rotation on falling edge */
            inst->In.P1_Fault = false;
            inst->In.P2_Fault = false;
            inst->In.Press = 3.0f;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_BOOL(inst->Out.P1, false, "No need: P1 off");
            ASSERT_BOOL(inst->Out.P2, false, "No need: P2 off");
            ASSERT_INT(inst->S.LeadPump, 2, "Rotation: LeadPump toggled to 2");
            /* Test 6: Pump needed again, LeadPump=2 */
            inst->In.Press = 1.0f;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_BOOL(inst->Out.P2, true, "LeadPump=2: P2 on");
            ASSERT_BOOL(inst->Out.P1, false, "LeadPump=2: P1 off");
            /* Test 7: P2 fault, LeadPump=2 → P1 takes over */
            inst->In.P2_Fault = true;
            g_test_step = 7;
            break;
        case 7:
            ASSERT_BOOL(inst->Out.P2, false, "P2 fault: P2 off");
            ASSERT_BOOL(inst->Out.P1, true, "P2 fault: P1 on");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case14_redundant_pump(void) {
    RedundantPump_t inst;
    case14_redundant_pump_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_BOOL(inst.Out.P1, false, "Initial: P1 off");
    ASSERT_BOOL(inst.Out.P2, false, "Initial: P2 off");
    ASSERT_INT(inst.S.LeadPump, 1, "Initial: LeadPump 1");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case14_redundant_pump_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


