/**
 * @file test_case05.c
 * @brief Tests for Case 05: Automated Gate Control
 * @requirement mapping: Case_Requirements.md -> Section #5
 */

#include "test_common.h"
#include "../examples/case05_automated_gate.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("05", (AutomatedGate_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    AutomatedGate_t *inst = (AutomatedGate_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Vehicle detected → open */
            inst->In.VehicleSen = true;
            g_test_step = 1;
            break;
        case 1:
            /* Open motor on, close motor off */
            if (inst->Out.MotorOpen == true && inst->Out.MotorClose == false) {
                /* Test 3: Limit open reached → stop */
                inst->In.LimitOpen = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Open motor off */
            if (inst->Out.MotorOpen == false) {
                /* Test 4: Close button → close */
                inst->In.VehicleSen = false;
                inst->In.LimitOpen = false;
                inst->In.CloseBtn = true;
                inst->In.PhotoCell = true;
                inst->In.LimitClose = false;
                g_test_step = 3;
            }
            break;
        case 3:
            /* Close motor on, open motor off */
            if (inst->Out.MotorClose == true && inst->Out.MotorOpen == false) {
                /* Test 5: Photo-cell breaks during close → reversal */
                inst->In.PhotoCell = false;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Reversal dwell: both motors off */
            if (inst->Out.MotorClose == false && inst->Out.MotorOpen == false) {
                /* Test 6: After reversal dwell (2000ms) → open */
                g_test_step = 5;
            }
            break;
        case 5:
            /* Post-reversal: open motor on */
            if (inst->Out.MotorOpen == true) {
                /* Test 7: Open button → open */
                inst->In.CloseBtn = false;
                inst->In.PhotoCell = true;
                inst->In.OpenBtn = true;
                inst->In.LimitOpen = false;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Open btn: open motor on */
            if (inst->Out.MotorOpen == true) {
                /* Test 8: Opening reaches its limit before closing is allowed. */
                inst->In.OpenBtn = false;
                inst->In.LimitOpen = true;
                inst->In.CloseBtn = true;
                inst->In.LimitClose = true;
                g_test_step = 7;
            }
            break;
        case 7:
            /* At both limit checks, neither motor may remain energized. */
            if (!inst->Out.MotorClose && !inst->Out.MotorOpen) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case05_automated_gate(void) {
    AutomatedGate_t inst;
    case05_automated_gate_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (no motion) ── */
    ASSERT_BOOL(inst.Out.MotorOpen, false, "Initial: open motor off");
    ASSERT_BOOL(inst.Out.MotorClose, false, "Initial: close motor off");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case05_automated_gate_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (limit close reached → stop) */
    ASSERT_BOOL(inst.Out.MotorClose, false, "Limit close: close motor off");
    ASSERT_BOOL(inst.Out.MotorOpen, false, "Limit open: open motor off");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


