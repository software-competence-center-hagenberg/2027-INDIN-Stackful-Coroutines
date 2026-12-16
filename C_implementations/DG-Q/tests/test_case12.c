/**
 * @file test_case12.c
 * @brief Tests for Case 12: Batch Mixing Process
 * @requirement mapping: Case_Requirements.md -> Section #12
 */

#include "test_common.h"
#include "../examples/case12_batch_mixing.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("12", (BatchMixing_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    BatchMixing_t *inst = (BatchMixing_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Lev1 → FILL2 */
            inst->In.Lev1 = true;
            g_test_step = 1;
            break;
        case 1:
            /* State FILL2, valve 2 on, valve 1 off */
            if (inst->S.State == S_FILL2 && inst->Out.V2 == true &&
                inst->Out.V1 == false) {
                /* Test 3: Lev2 → MIX */
                inst->In.Lev2 = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* State MIX, mixer on, valve 2 off */
            if (inst->S.State == S_MIX && inst->Out.Mixer == true &&
                inst->Out.V2 == false) {
                /* Test 4: Mix timer (60000ms) → IDLE */
                g_test_step = 3;
            }
            break;
        case 3:
            /* State IDLE, mixer off */
            if (inst->S.State == S_IDLE && inst->Out.Mixer == false) {
                /* Test 5: IDLE restarts batch → FILL1 */
                g_test_step = 4;
            }
            break;
        case 4:
            /* State FILL1 (restart), valve 1 on */
            if (inst->S.State == S_FILL1 && inst->Out.V1 == true) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case12_batch_mixing(void) {
    BatchMixing_t inst;
    case12_batch_mixing_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_INT(inst.S.State, S_FILL1, "Initial: state FILL1");
    ASSERT_BOOL(inst.Out.Mixer, false, "Initial: mixer off");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case12_batch_mixing_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (IDLE restarts batch → FILL1) */
    ASSERT_INT(inst.S.State, S_FILL1, "Idle: state FILL1 (restart)");
    ASSERT_BOOL(inst.Out.V1, true, "Idle: valve 1 on");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


