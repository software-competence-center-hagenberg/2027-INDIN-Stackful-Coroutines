/**
 * @file test_case01.c
 * @brief Tests for Case 01: Conveyor Belt Control
 * @requirement mapping: Case_Requirements.md -> Section #1
 *
 * Coroutine test pattern: the whole test runs in ONE cr_run_scheduler call.
 * The on_scan hook is a state machine that advances mock time, sets inputs
 * at the right moment, and returns false when the test is done.
 */

#include "test_common.h"
#include "../examples/case01_conveyor_belt.h"
#include "../../../D_verification/trace_support/trace_case01.h"

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;
static void trace_observer(cr_t *cr) {
    trace_case01_sample((const ConveyorBelt_t *)cr_inst(cr));
}

static bool test_scan_hook(cr_t *cr) {
    ConveyorBelt_t *inst = (ConveyorBelt_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: E-Stop active (FALSE) prevents start */
            inst->In.EStop = false;
            inst->In.StartBtn = true;
            g_test_step = 1;
            break;
        case 1:
            /* E-Stop forces IDLE — motor off, state IDLE */
            if (inst->Out.ConveyorMotor == false && inst->S.State == S_IDLE) {
                /* Test 3: Start with E-Stop healthy */
                inst->In.EStop = true;
                inst->In.StartBtn = true;
                inst->In.JamSensor = false;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Motor on, state RUNNING */
            if (inst->Out.ConveyorMotor == true && inst->S.State == S_RUNNING) {
                /* Test 4: Stop button */
                inst->In.StartBtn = false;
                inst->In.StopBtn = true;
                g_test_step = 3;
            }
            break;
        case 3:
            /* Stop button forces IDLE — motor off, state IDLE */
            if (inst->Out.ConveyorMotor == false && inst->S.State == S_IDLE) {
                /* Test 5: Jam detection and fault */
                inst->In.StopBtn = false;
                inst->In.StartBtn = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Motor on, state RUNNING */
            if (inst->Out.ConveyorMotor == true && inst->S.State == S_RUNNING) {
                /* Activate jam sensor */
                inst->In.StartBtn = false;
                inst->In.JamSensor = true;
                g_test_step = 5;
            }
            break;
        case 5:
            /* Advance past jam timeout (3000ms) → FAULT */
            if (inst->S.State == S_FAULT) {
                /* Test 6: Reset from fault */
                inst->In.JamSensor = false;
                inst->In.StartBtn = true;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Reset accepted — back to RUNNING (auto-restart) */
            if (inst->S.State == S_RUNNING) {
                /* Test 7: E-Stop during running */
                inst->In.StartBtn = false;
                inst->In.EStop = false;
                g_test_step = 7;
            }
            break;
        case 7:
            /* E-Stop forces IDLE — motor off, state IDLE */
            if (inst->Out.ConveyorMotor == false && inst->S.State == S_IDLE) {
                inst->In.EStop = true;
                inst->In.StartBtn = true;
                g_test_step = 8;
            }
            break;
        case 8:
            /* Recovery must restart the sequence, not leave a stale jam wait. */
            if (inst->Out.ConveyorMotor && inst->S.State == S_RUNNING) {
                inst->In.StopBtn = true;
                g_test_step = 9;
            }
            break;
        case 9:
            if (!inst->Out.ConveyorMotor && inst->S.State == S_IDLE) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case01_conveyor_belt(void) {
    ConveyorBelt_t inst;
    case01_conveyor_belt_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_BOOL(inst.Out.ConveyorMotor, false, "Initial: motor off");
    ASSERT_BOOL(inst.Out.FaultLamp, false, "Initial: fault lamp off");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    trace_case01_reset();
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case01_conveyor_belt_cyclic);
    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (after E-Stop during running) */
    ASSERT_BOOL(inst.Out.ConveyorMotor, false, "E-Stop: motor off");
    ASSERT_INT(inst.S.State, S_IDLE, "E-Stop: state IDLE");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


