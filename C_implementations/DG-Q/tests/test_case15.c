/**
 * @file test_case15.c
 * @brief Tests for Case 15: Escalator Control
 * @requirement mapping: Case_Requirements.md -> Section #15
 */

#include "test_common.h"
#include "../examples/case15_escalator_control.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("15", (EscalatorControl_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    EscalatorControl_t *inst = (EscalatorControl_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: E-Stop active (FALSE) prevents start */
            inst->In.EStop = false;
            inst->In.Dir = true;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_BOOL(inst->Out.Motor, false, "E-Stop: motor off");
            ASSERT_BOOL(inst->Out.Brake, false, "E-Stop: brake off");
            /* Test 3: E-Stop healthy, Dir active → Brake engages */
            inst->In.EStop = true;
            inst->In.Dir = true;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_BOOL(inst->Out.Brake, true, "Dir: brake on");
            ASSERT_BOOL(inst->Out.Motor, false, "Dir: motor off (delay not elapsed)");
            /* Test 4: After brake delay → Motor starts */
            g_test_step = 3;
            break;
        case 3:
            ASSERT_BOOL(inst->Out.Motor, true, "Delay elapsed: motor on");
            ASSERT_BOOL(inst->Out.Brake, true, "Delay elapsed: brake still on");
            /* Test 5: Overload → Motor off */
            inst->In.Load = true;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_BOOL(inst->Out.Motor, false, "Overload: motor off");
            ASSERT_BOOL(inst->Out.Brake, true, "Overload: brake still on");
            /* Test 6: E-Stop released → all off */
            inst->In.Load = false;
            inst->In.EStop = false;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_BOOL(inst->Out.Motor, false, "E-Stop released: motor off");
            ASSERT_BOOL(inst->Out.Brake, false, "E-Stop released: brake off");
            /* Test 7: Dir released → Brake off, Motor off */
            inst->In.EStop = true;
            inst->In.Dir = false;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_BOOL(inst->Out.Brake, false, "Dir released: brake off");
            ASSERT_BOOL(inst->Out.Motor, false, "Dir released: motor off");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case15_escalator_control(void) {
    EscalatorControl_t inst;
    case15_escalator_control_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_BOOL(inst.Out.Motor, false, "Initial: motor off");
    ASSERT_BOOL(inst.Out.Brake, false, "Initial: brake off");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case15_escalator_control_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


