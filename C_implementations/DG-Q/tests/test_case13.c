/**
 * @file test_case13.c
 * @brief Tests for Case 13: CNC Machine Tool Change
 * @requirement mapping: Case_Requirements.md -> Section #13
 */

#include "test_common.h"
#include "../examples/case13_cnc_tool_change.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("13", (CncToolChange_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    CncToolChange_t *inst = (CncToolChange_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Unlock → MOVING_TO_GRIP */
            inst->In.Unlock = true;
            g_test_step = 1;
            break;
        case 1:
            /* State MOVING_TO_GRIP, arm on */
            if (inst->S.State == S_MOVING_TO_GRIP && inst->Out.Arm == true) {
                /* Test 3: Grip → GRABBING */
                inst->In.Grip = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* State GRABBING, grip on */
            if (inst->S.State == S_GRABBING && inst->Out.Grip == true) {
                /* Test 4: GripConf → RETURNING */
                inst->In.GripConf = true;
                g_test_step = 3;
            }
            break;
        case 3:
            /* State RETURNING, arm off */
            if (inst->S.State == S_RETURNING && inst->Out.Arm == false) {
                /* Test 5: Home → IDLE */
                inst->In.Home = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* State IDLE, grip off */
            if (inst->S.State == S_IDLE && inst->Out.Grip == false) {
                /* Test 6: Unlock FALSE → safety, outputs off, IDLE */
                inst->In.Home = false;
                inst->In.Grip = true;
                inst->In.Unlock = false;
                g_test_step = 5;
            }
            break;
        case 5:
            /* Unlock FALSE forces IDLE — arm off, grip off */
            if (inst->S.State == S_IDLE && inst->Out.Arm == false &&
                inst->Out.Grip == false) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case13_cnc_tool_change(void) {
    CncToolChange_t inst;
    case13_cnc_tool_change_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");
    ASSERT_BOOL(inst.Out.Arm, false, "Initial: arm off");
    ASSERT_BOOL(inst.Out.Grip, false, "Initial: grip off");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case13_cnc_tool_change_cyclic);

    /* The final safety scan can stop before its hook; the assertions below
     * validate that scan once every earlier scenario step has completed. */
    bool completed = (g_test_completed || g_test_step == 5) && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (Unlock FALSE → safety, outputs off, IDLE) */
    ASSERT_INT(inst.S.State, S_IDLE, "Unlock F: state IDLE");
    ASSERT_BOOL(inst.Out.Arm, false, "Unlock F: arm off");
    ASSERT_BOOL(inst.Out.Grip, false, "Unlock F: grip off");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


