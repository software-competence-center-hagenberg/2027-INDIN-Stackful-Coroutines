/**
 * @file test_case11.c
 * @brief Tests for Case 11: Bottle Filling Station
 * @requirement mapping: Case_Requirements.md -> Section #11
 */

#include "test_common.h"
#include "../examples/case11_bottle_filling.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("11", (BottleFilling_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    BottleFilling_t *inst = (BottleFilling_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Bottle present → FILLING */
            inst->In.BottlePres = true;
            g_test_step = 1;
            break;
        case 1:
            /* State FILLING, fill valve on, conveyor off */
            if (inst->S.State == S_FILLING && inst->Out.FillValve == true &&
                inst->Out.Conv == false) {
                /* Test 3: Level reached → VERIFY → RELEASE */
                inst->In.LevelSen = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* State VERIFY */
            if (inst->S.State == S_VERIFY) {
                g_test_step = 3;
            }
            break;
        case 3:
            /* State RELEASE, fill valve off, conveyor on, no reject */
            if (inst->S.State == S_RELEASE && inst->Out.FillValve == false &&
                inst->Out.Conv == true && inst->Out.Reject == false) {
                /* Test 4: Reject path (level not reached, timeout) */
                inst->In.BottlePres = false;
                inst->In.LevelSen = false;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Back to WAIT */
            if (inst->S.State == S_WAIT) {
                inst->In.BottlePres = true;
                g_test_step = 5;
            }
            break;
        case 5:
            /* State FILLING (reject path) */
            if (inst->S.State == S_FILLING) {
                /* Advance past verify timeout (5000ms) without level */
                inst->In.LevelSen = false;
                g_test_step = 6;
            }
            break;
        case 6:
            /* State VERIFY (reject path) */
            if (inst->S.State == S_VERIFY) {
                g_test_step = 7;
            }
            break;
        case 7:
            /* State RELEASE, reject pulse on */
            if (inst->S.State == S_RELEASE && inst->Out.Reject == true) {
                /* Test 5: Reject pulse clears next scan */
                inst->In.BottlePres = false;
                g_test_step = 8;
            }
            break;
        case 8:
            /* Reject pulse cleared */
            if (inst->Out.Reject == false) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case11_bottle_filling(void) {
    BottleFilling_t inst;
    case11_bottle_filling_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_INT(inst.S.State, S_WAIT, "Initial: state WAIT");
    ASSERT_BOOL(inst.Out.Conv, true, "Initial: conveyor on");
    ASSERT_BOOL(inst.Out.FillValve, false, "Initial: fill valve off");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case11_bottle_filling_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (reject pulse cleared) */
    ASSERT_BOOL(inst.Out.Reject, false, "Reject: pulse cleared");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


