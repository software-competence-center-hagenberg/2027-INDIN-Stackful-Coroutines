/**
 * @file test_case18.c
 * @brief Tests for Case 18: Elevator Control
 * @requirement mapping: Case_Requirements.md -> Section #18
 */

#include "test_common.h"
#include "../examples/case18_elevator_control.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("18", (ElevatorControl_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    ElevatorControl_t *inst = (ElevatorControl_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Door open (NC: Door==F) → safety interlock */
            inst->In.Door = false;
            inst->In.Call[2] = true;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_BOOL(inst->Out.Up, false, "Door open: Up off");
            ASSERT_BOOL(inst->Out.Down, false, "Door open: Down off");
            /* Test 3: Door closed, call for floor 2 → MOVING, Up */
            inst->In.Door = true;
            inst->In.Call[2] = true;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_INT(inst->S.State, S_MOVING, "Call: state MOVING");
            ASSERT_BOOL(inst->Out.Up, true, "Call: Up on (moving up)");
            ASSERT_BOOL(inst->Out.Down, false, "Call: Down off");
            /* Test 4: Arrival at floor 2 → STOPPING, DoorOpen */
            inst->In.Floor[2] = true;
            g_test_step = 3;
            break;
        case 3:
            ASSERT_INT(inst->S.State, S_STOPPING, "Arrival: state STOPPING");
            ASSERT_BOOL(inst->Out.Up, false, "Arrival: Up off");
            ASSERT_BOOL(inst->Out.Down, false, "Arrival: Down off");
            ASSERT_BOOL(inst->Out.DoorOpen, true, "Arrival: DoorOpen on");
            ASSERT_INT(inst->S.CurrentFloor, 2, "Arrival: CurrentFloor 2");
            /* Test 5: Door closed → back to IDLE */
            inst->In.Floor[2] = false;
            inst->In.Call[2] = false;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_INT(inst->S.State, S_IDLE, "Door closed: state IDLE");
            ASSERT_BOOL(inst->Out.DoorOpen, false, "Door closed: DoorOpen off");
            /* Test 6: Call for floor 0 (down) → MOVING, Down */
            inst->In.Call[0] = true;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_INT(inst->S.State, S_MOVING, "Call 0: state MOVING");
            ASSERT_BOOL(inst->Out.Down, true, "Call 0: Down on (moving down)");
            ASSERT_BOOL(inst->Out.Up, false, "Call 0: Up off");
            /* Test 7: Arrival at floor 0 → STOPPING */
            inst->In.Floor[0] = true;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_INT(inst->S.State, S_STOPPING, "Arrival 0: state STOPPING");
            ASSERT_INT(inst->S.CurrentFloor, 0, "Arrival 0: CurrentFloor 0");
            /* Test 8: Door closed → IDLE */
            inst->In.Floor[0] = false;
            inst->In.Call[0] = false;
            g_test_step = 7;
            break;
        case 7:
            ASSERT_INT(inst->S.State, S_IDLE, "Door closed 0: state IDLE");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case18_elevator_control(void) {
    ElevatorControl_t inst;
    case18_elevator_control_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_BOOL(inst.Out.Up, false, "Initial: Up off");
    ASSERT_BOOL(inst.Out.Down, false, "Initial: Down off");
    ASSERT_BOOL(inst.Out.DoorOpen, false, "Initial: DoorOpen off");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case18_elevator_control_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


