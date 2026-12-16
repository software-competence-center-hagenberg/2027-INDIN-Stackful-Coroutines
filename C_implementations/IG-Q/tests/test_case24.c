#include "test_common.h"
#include "../examples/case24_robot_pick_place.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case24_robot_pick_place_cyclic(p) do { case24_robot_pick_place_cyclic(p); TRACE_CASE_SAMPLE("24", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case24_robot_pick_place() {
    printf("Running Case #24: Industrial Robot...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    RobotPickPlace_t robot;
    case24_robot_pick_place_init(&robot);
    robot.In.SafetyZone = true; // Healthy

    // 1. Start Pick
    robot.In.Obj = true;
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PICK, "Should transition to PICK");
    ASSERT_BOOL(robot.Out.Vac, true, "Vacuum should be active");

    // 2. Move to Place
    advance_mock_time(600);
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PLACE, "Should transition to PLACE after timeout");
    ASSERT_BOOL(robot.Out.Vac, false, "Vacuum should release at place");

    // 3. Safety Violation
    robot.In.SafetyZone = false;
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_FAULT, "Should transition to FAULT on safety break");

    // 4. Full cycle: IDLE -> PICK -> PLACE -> IDLE with position assertions
    RobotPickPlace_t robot2;
    case24_robot_pick_place_init(&robot2);
    set_mock_time(0);
    robot2.In.SafetyZone = true;
    robot2.In.Obj = true;
    robot2.In.Lim[0] = false;
    robot2.In.Lim[1] = false;
    robot2.In.Lim[2] = false;
    case24_robot_pick_place_cyclic(&robot2);
    ASSERT_INT(robot2.S.State, S_PICK, "Full cycle: IDLE -> PICK");
    ASSERT_BOOL(robot2.Out.Vac, true, "Vacuum ON during pick");
    ASSERT_REAL(robot2.Out.Joint[0], 10.0f, 0.01f, "Joint[0] at pick position (10.0)");
    ASSERT_REAL(robot2.Out.Joint[1], 20.0f, 0.01f, "Joint[1] at pick position (20.0)");

    // Pick dwell timer expires -> transition to PLACE
    advance_mock_time(600);
    case24_robot_pick_place_cyclic(&robot2);
    ASSERT_INT(robot2.S.State, S_PLACE, "Full cycle: PICK -> PLACE");
    ASSERT_BOOL(robot2.Out.Vac, false, "Vacuum OFF at place");
    ASSERT_REAL(robot2.Out.Joint[0], 50.0f, 0.01f, "Joint[0] at place position (50.0)");
    ASSERT_REAL(robot2.Out.Joint[1], 60.0f, 0.01f, "Joint[1] at place position (60.0)");

    // PLACE has a 300ms dwell before returning to IDLE
    case24_robot_pick_place_cyclic(&robot2);  // Timer initializes on first entry
    advance_mock_time(350);
    case24_robot_pick_place_cyclic(&robot2);
    ASSERT_INT(robot2.S.State, S_IDLE, "Full cycle: PLACE -> IDLE after dwell");
    ASSERT_BOOL(robot2.Out.Vac, false, "Vacuum OFF in IDLE");
    ASSERT_REAL(robot2.Out.Joint[0], 0.0f, 0.01f, "Joint[0] returned to IDLE (0.0)");
    ASSERT_REAL(robot2.Out.Joint[1], 0.0f, 0.01f, "Joint[1] returned to IDLE (0.0)");

    // 5. Fault recovery: from S_FAULT, clear safety and limits -> S_IDLE
    RobotPickPlace_t robot3;
    case24_robot_pick_place_init(&robot3);
    robot3.In.SafetyZone = false;
    case24_robot_pick_place_cyclic(&robot3);  // -> S_FAULT
    ASSERT_INT(robot3.S.State, S_FAULT, "Should be in FAULT state");
    // Clear safety zone and all joint limits
    robot3.In.SafetyZone = true;
    robot3.In.Lim[0] = false;
    robot3.In.Lim[1] = false;
    robot3.In.Lim[2] = false;
    case24_robot_pick_place_cyclic(&robot3);
    ASSERT_INT(robot3.S.State, S_IDLE, "Should recover to IDLE when safety restored");
    ASSERT_BOOL(robot3.Out.Vac, false, "Vacuum OFF after fault recovery");
    ASSERT_REAL(robot3.Out.Joint[0], 0.0f, 0.01f, "Joint[0] at IDLE position after recovery");
    ASSERT_REAL(robot3.Out.Joint[1], 0.0f, 0.01f, "Joint[1] at IDLE position after recovery");

    // 6. Joint limit fault: In.Lim[1] triggers S_FAULT
    RobotPickPlace_t robot4;
    case24_robot_pick_place_init(&robot4);
    robot4.In.SafetyZone = true;
    robot4.In.Obj = true;
    robot4.In.Lim[1] = true;  // Joint limit exceeded on axis 1
    case24_robot_pick_place_cyclic(&robot4);
    ASSERT_INT(robot4.S.State, S_FAULT, "Should fault on joint limit exceeded");
    ASSERT_BOOL(robot4.Out.Vac, false, "Vacuum OFF on joint limit fault");

    // 7. Default switch case — corrupt state recovers to safe state
    robot.S.State = (RobotState_t)999;
    robot.In.SafetyZone = true;  // Ensure safety is clear so default case can recover
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_IDLE, "Should recover from invalid state to IDLE");
    ASSERT_BOOL(robot.Out.Vac, false, "Vacuum must be OFF after state recovery");

    printf("  [PASS] Case #24\n");
    return true;
}

