/**
 * @file test_case03.c
 * @brief Tests for Case 03: Motor Star-Delta Starter
 * @requirement mapping: Case_Requirements.md -> Section #3
 */

#include "test_common.h"
#include "../examples/case03_motor_stardelta.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("03", (MotorStarDelta_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    MotorStarDelta_t *inst = (MotorStarDelta_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: E-Stop active prevents start */
            inst->In.EStop = false;
            inst->In.StartBtn = true;
            g_test_step = 1;
            break;
        case 1:
            /* E-Stop forces OFF — main off, state OFF */
            if (inst->Out.MainCont == false && inst->S.State == S_OFF) {
                /* Test 3: Start → STAR */
                inst->In.EStop = true;
                inst->In.StartBtn = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Main on, star on, state STAR */
            if (inst->Out.MainCont == true && inst->Out.StarCont == true &&
                inst->Out.DeltaCont == false && inst->S.State == S_STAR) {
                /* Test 4: STAR → DWELL after TStar (5000ms) */
                inst->In.StartBtn = false;
                g_test_step = 3;
            }
            break;
        case 3:
            /* Main on, star off, state DWELL */
            if (inst->Out.MainCont == true && inst->Out.StarCont == false &&
                inst->Out.DeltaCont == false && inst->S.State == S_DWELL) {
                /* Test 5: DWELL → DELTA after TDwell (500ms) */
                g_test_step = 4;
            }
            break;
        case 4:
            /* Main on, delta on, state DELTA */
            if (inst->Out.MainCont == true && inst->Out.StarCont == false &&
                inst->Out.DeltaCont == true && inst->S.State == S_DELTA) {
                /* Test 6: Stop button → OFF */
                inst->In.StopBtn = true;
                g_test_step = 5;
            }
            break;
        case 5:
            /* Stop button forces OFF — all off, state OFF */
            if (inst->Out.MainCont == false && inst->Out.StarCont == false &&
                inst->Out.DeltaCont == false && inst->S.State == S_OFF) {
                /* Test 7: Overload during running → OFF */
                inst->In.StopBtn = false;
                inst->In.StartBtn = true;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Back to STAR */
            if (inst->S.State == S_STAR) {
                inst->In.StartBtn = false;
                inst->In.Overload = true;
                g_test_step = 7;
            }
            break;
        case 7:
            /* Overload forces OFF — main off, state OFF */
            if (inst->Out.MainCont == false && inst->S.State == S_OFF) {
                /* Test 8: E-Stop during running → OFF */
                inst->In.Overload = false;
                inst->In.StartBtn = true;
                g_test_step = 8;
            }
            break;
        case 8:
            /* Back to STAR */
            if (inst->S.State == S_STAR) {
                inst->In.StartBtn = false;
                inst->In.EStop = false;
                g_test_step = 9;
            }
            break;
        case 9:
            /* E-Stop forces OFF — main off, state OFF */
            if (inst->Out.MainCont == false && inst->S.State == S_OFF) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case03_motor_stardelta(void) {
    MotorStarDelta_t inst;
    case03_motor_stardelta_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (OFF) ── */
    ASSERT_BOOL(inst.Out.MainCont, false, "Initial: main off");
    ASSERT_BOOL(inst.Out.StarCont, false, "Initial: star off");
    ASSERT_BOOL(inst.Out.DeltaCont, false, "Initial: delta off");
    ASSERT_INT(inst.S.State, S_OFF, "Initial: state OFF");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case03_motor_stardelta_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (after E-Stop during running) */
    ASSERT_BOOL(inst.Out.MainCont, false, "E-Stop: main off");
    ASSERT_INT(inst.S.State, S_OFF, "E-Stop: state OFF");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


