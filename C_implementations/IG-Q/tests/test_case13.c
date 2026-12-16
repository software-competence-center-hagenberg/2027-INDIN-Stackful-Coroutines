#include "test_common.h"
#include "../examples/case13_cnc_tool_change.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case13_cnc_tool_change_cyclic(p) do { case13_cnc_tool_change_cyclic(p); TRACE_CASE_SAMPLE("13", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case13_cnc_tool_change() {
    printf("Running Case #13: CNC Tool Change...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    CNCToolChange_t cnc;
    case13_cnc_tool_change_init(&cnc);

    // 1. Start: Unlock spindle
    cnc.In.Unlock = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_MOVING_TO_GRIP, "Should start moving to grip");
    ASSERT_BOOL(cnc.Out.Arm, true, "Arm motor should be active");

    // 2. Reach Grip
    cnc.In.Grip = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_GRABBING, "Should be in GRABBING state");
    ASSERT_BOOL(cnc.Out.Grip, true, "Gripper should actuate");

    // 3. Confirm Grip -> Return
    cnc.In.GripConf = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_RETURNING, "Should transition to RETURNING");
    ASSERT_BOOL(cnc.Out.Arm, true, "Arm motor should move back to home");

    // 4. Reach Home
    cnc.In.Home = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_IDLE, "Should return to IDLE");

    // 5. Mid-cycle abort: In.Unlock goes false during S_GRABBING
    //    Safety override forces all outputs OFF and transitions to S_FAULT
    cnc.In.Unlock = true;
    cnc.In.Grip = true;
    cnc.In.Home = true;
    case13_cnc_tool_change_cyclic(&cnc);  // S_IDLE -> S_MOVING_TO_GRIP (Unlock && Home)
    case13_cnc_tool_change_cyclic(&cnc);  // S_MOVING_TO_GRIP -> S_GRABBING (Grip sensor true)
    ASSERT_INT(cnc.S.State, S_GRABBING, "Should be in GRABBING state");
    cnc.In.Unlock = false;  // Spindle locks mid-cycle
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_FAULT, "Should abort to FAULT on unlock lost mid-cycle");
    ASSERT_BOOL(cnc.Out.Arm, false, "Arm must be OFF after abort");
    ASSERT_BOOL(cnc.Out.Grip, false, "Gripper must be OFF after abort");

    // 5b. Fault recovery: re-unlock spindle -> S_IDLE
    cnc.In.Unlock = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_IDLE, "Should recover to IDLE when spindle re-unlocked");

    // 6. Default case: unknown state resets to IDLE with all outputs OFF
    cnc.S.State = (ToolChangeState_t)999;  // Invalid enum value
    cnc.Out.Arm = true;
    cnc.Out.Grip = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_INT(cnc.S.State, S_IDLE, "Unknown state should reset to IDLE");
    ASSERT_BOOL(cnc.Out.Arm, false, "Arm must be OFF after state reset");
    ASSERT_BOOL(cnc.Out.Grip, false, "Gripper must be OFF after state reset");

    printf("  [PASS] Case #13\n");
    return true;
}

