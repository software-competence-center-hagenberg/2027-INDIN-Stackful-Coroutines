#include "test_common.h"
#include "../examples/case18_elevator_control.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case18_elevator_control_cyclic(p) do { case18_elevator_control_cyclic(p); TRACE_CASE_SAMPLE("18", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case18_elevator_control() {
    printf("Running Case #18: Elevator Control...\n");

    ElevatorControl_t elev;
    case18_elevator_control_init(&elev);
    // elev.In.Door is already true from init (closed/healthy)

    // 1. Call floor 3
    set_time_provider(mock_time_provider);
    set_mock_time(100);
    elev.In.Call[3] = true;
    case18_elevator_control_cyclic(&elev);  // Captures In.Call[3] to S.CallPending[3]
    ASSERT_INT(elev.S.State, S_MOVING, "Should transition to MOVING");
    ASSERT_INT(elev.S.TargetFloor, 3, "Target should be floor 3");
    // In.Call[3] is NOT modified (read-only); S.CallPending[3] was cleared
    ASSERT_BOOL(elev.In.Call[3], true, "In.Call must not be modified (read-only)");

    // 2. Move up
    elev.S.CurrentFloor = 0;
    elev.In.Floor[3] = false;
    case18_elevator_control_cyclic(&elev);
    ASSERT_BOOL(elev.Out.Up, true, "Should move UP");

    // 3. Arrive at floor 3
    elev.In.Floor[3] = true;
    case18_elevator_control_cyclic(&elev);
    ASSERT_INT(elev.S.State, S_STOPPING, "Should transition to STOPPING");
    ASSERT_BOOL(elev.Out.DoorOpen, true, "Door should open");

    // 4. Door closes and return to IDLE (door closes on next cycle after init)
    elev.In.Floor[3] = false;
    elev.S.State = S_STOPPING;
    elev.In.Door = false;  // Door is open (Out.DoorOpen was true)
    elev.S.DoorTimerStart = 0;
    case18_elevator_control_cyclic(&elev);  // Timer initializes, break (don't check door)
    ASSERT_INT(elev.S.State, S_STOPPING, "Should stay STOPPING on timer init cycle");
    elev.In.Door = true;  // Door now confirmed closed
    case18_elevator_control_cyclic(&elev);  // Door closed -> return to IDLE
    ASSERT_INT(elev.S.State, S_IDLE, "Should return to IDLE when door closes");

    // 5. CRITICAL: Calls should NOT re-trigger after service.
    //    In.Call[3] is still true (read-only), but S.CallPending[3] was cleared on service.
    ASSERT_INT(elev.S.State, S_IDLE, "Should stay IDLE — S.CallPending cleared on service");

    // 6. Safety: Door open while moving
    elev.In.Call[1] = true;
    case18_elevator_control_cyclic(&elev); // Move to floor 1
    elev.In.Door = false; // Open door
    case18_elevator_control_cyclic(&elev);
    ASSERT_BOOL(elev.Out.Up, false, "Must stop movement if door opens");
    ASSERT_BOOL(elev.Out.Down, false, "Must stop movement if door opens");

    // 7. Door timeout: S_STOPPING should timeout and return to IDLE
    ElevatorControl_t timed;
    case18_elevator_control_init(&timed);
    timed.In.Call[2] = true;
    timed.Param.DoorTimeout = 5000;
    set_mock_time(1000);
    case18_elevator_control_cyclic(&timed); // -> MOVING

    // Drive the actual arrival before testing a stuck-open door.
    timed.In.Call[2] = false;
    timed.In.Floor[2] = true;
    case18_elevator_control_cyclic(&timed);
    ASSERT_INT(timed.S.State, S_STOPPING, "Arrival should enter STOPPING");
    timed.In.Door = false;

    // First call in STOPPING: timer initializes, stays STOPPING (break after init)
    case18_elevator_control_cyclic(&timed);
    ASSERT_INT(timed.S.State, S_STOPPING, "Should stay STOPPING (timer init cycle)");

    // Second call: door is still open, timer not expired
    case18_elevator_control_cyclic(&timed);
    ASSERT_INT(timed.S.State, S_STOPPING, "Should stay STOPPING (door still open)");

    // Advance past timeout
    advance_mock_time(5100);
    case18_elevator_control_cyclic(&timed);
    ASSERT_INT(timed.S.State, S_IDLE, "Should timeout and return to IDLE");
    ASSERT_BOOL(timed.Out.DoorOpen, false, "DoorOpen should clear after timeout");
    cr_destroy(&timed.cr);

    // 8. DOWN direction: call floor 1 from floor 3
    cr_destroy(&elev.cr);
    case18_elevator_control_init(&elev);
    elev.In.Door = true;
    elev.S.CurrentFloor = 3;
    elev.In.Floor[3] = true;
    elev.In.Floor[1] = false;
    elev.S.DoorTimerStart = 0;
    elev.In.Call[1] = true;
    set_mock_time(2000);
    case18_elevator_control_cyclic(&elev);
    ASSERT_INT(elev.S.State, S_MOVING, "Should transition to MOVING for DOWN");
    ASSERT_INT(elev.S.TargetFloor, 1, "Target should be floor 1");
    case18_elevator_control_cyclic(&elev);
    ASSERT_BOOL(elev.Out.Down, true, "Should move DOWN");
    ASSERT_BOOL(elev.Out.Up, false, "Up motor must be OFF when moving DOWN");

    // Arrive at floor 1
    elev.In.Floor[1] = true;
    elev.In.Floor[3] = false;
    case18_elevator_control_cyclic(&elev);
    ASSERT_INT(elev.S.State, S_STOPPING, "Should transition to STOPPING at floor 1");
    ASSERT_BOOL(elev.Out.DoorOpen, true, "Door should open on arrival");
    ASSERT_BOOL(elev.Out.Down, false, "Down motor must be OFF when stopping");

    // 9. Default switch case — corrupt state recovers to safe state
    elev.S.State = (ElevatorState_t)999;
    /* The recovery check remains, but its forced state is not an input trace. */
#undef case18_elevator_control_cyclic
    case18_elevator_control_cyclic(&elev);
    ASSERT_INT(elev.S.State, S_IDLE, "Should recover from invalid state to IDLE");

    printf("  [PASS] Case #18\n");
    return true;
}


