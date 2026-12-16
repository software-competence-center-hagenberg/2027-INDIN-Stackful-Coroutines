/**
 * @file test_case07.c
 * @brief Tests for Case 07: Silo Weighing Control
 * @requirement mapping: Case_Requirements.md -> Section #7
 */

#include "test_common.h"
#include "../examples/case07_silo_weighing.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("07", (SiloWeighing_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    SiloWeighing_t *inst = (SiloWeighing_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 1: Initial state (empty silo) — tare weight only */
            inst->In.LoadCell = 100.0f;
            g_test_step = 1;
            break;
        case 1:
            /* Net ~0, no alarm, no discharge */
            if (inst->S.NetWeight < 0.1f && inst->Out.FillAlarm == false &&
                inst->Out.Discharge == false) {
                /* Test 2: Normal fill (below target) */
                inst->In.LoadCell = 400.0f;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Net 300, no alarm */
            if (inst->S.NetWeight > 299.9f && inst->S.NetWeight < 300.1f &&
                inst->Out.FillAlarm == false) {
                /* Test 3: Fill alarm (at target) */
                inst->In.LoadCell = 600.0f;
                g_test_step = 3;
            }
            break;
        case 3:
            /* Net 500, alarm on */
            if (inst->S.NetWeight > 499.9f && inst->S.NetWeight < 500.1f &&
                inst->Out.FillAlarm == true) {
                /* Test 4: Fill alarm (above target) */
                inst->In.LoadCell = 700.0f;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Net 600, alarm on */
            if (inst->S.NetWeight > 599.9f && inst->S.NetWeight < 600.1f &&
                inst->Out.FillAlarm == true) {
                /* Test 5: Discharge command (above threshold) */
                inst->In.CmdDischarge = true;
                inst->In.LoadCell = 500.0f;
                g_test_step = 5;
            }
            break;
        case 5:
            /* Discharge on, no alarm (below target) */
            if (inst->Out.Discharge == true && inst->Out.FillAlarm == false) {
                /* Test 6: Discharge stops at threshold */
                inst->In.LoadCell = 100.1f;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Discharge off (at threshold) */
            if (inst->Out.Discharge == false) {
                /* Test 7: Discharge stops below threshold */
                inst->In.LoadCell = 100.0f;
                g_test_step = 7;
            }
            break;
        case 7:
            /* Discharge off (below threshold) */
            if (inst->Out.Discharge == false) {
                /* Test 8: No discharge command */
                inst->In.CmdDischarge = false;
                inst->In.LoadCell = 500.0f;
                g_test_step = 8;
            }
            break;
        case 8:
            /* Discharge off (no cmd) */
            if (inst->Out.Discharge == false) {
                /* Test 9: Fill alarm clears when below target */
                inst->In.LoadCell = 550.0f;
                g_test_step = 9;
            }
            break;
        case 9:
            /* Below target: alarm off */
            if (inst->Out.FillAlarm == false) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case07_silo_weighing(void) {
    SiloWeighing_t inst;
    case07_silo_weighing_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case07_silo_weighing_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (fill alarm clears when below target) */
    ASSERT_BOOL(inst.Out.FillAlarm, false, "Below target: alarm off");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


