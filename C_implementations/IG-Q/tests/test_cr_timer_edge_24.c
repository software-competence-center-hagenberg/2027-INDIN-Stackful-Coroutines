/**
 * @file test_cr_timer_edge_24.c
 * @brief Persistent sequence and exact timer-boundary regression tests
 */
#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case24_robot_pick_place.h"

bool cr_test_timer_edge_24(void)
{
    printf("Running case24 Timer Boundary Tests...\n");
    RobotPickPlace_t robot;
    set_time_provider(mock_time_provider);
    set_mock_time(100);
    case24_robot_pick_place_init(&robot);
    robot.In.Obj = true;
    case24_robot_pick_place_cyclic(&robot);
    robot.In.Obj = false;
    advance_mock_time(499);
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PICK, "Removing the object does not restart an active pick");
    ASSERT_BOOL(robot.Out.Vac, true, "Vacuum stays on during pick dwell");
    advance_mock_time(1);
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PLACE, "Pick completes at 500 ms");
    ASSERT_BOOL(robot.Out.Vac, false, "Vacuum releases at PLACE");
    advance_mock_time(299);
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PLACE, "Place dwell lasts its full duration");
    advance_mock_time(1);
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_IDLE, "Place completes at 300 ms");
    cr_destroy(&robot.cr);
    return true;
}
