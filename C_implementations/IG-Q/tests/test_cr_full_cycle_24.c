/**
 * @file test_cr_full_cycle_24.c
 * @brief Input-driven test for case24 — Robot Pick & Place
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case24_robot_pick_place.h"

bool cr_test_full_cycle_24(void)
{
    printf("Running case24 Input-Driven Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    RobotPickPlace_t robot;
    case24_robot_pick_place_init(&robot);
    robot.In.SafetyZone = true;

    /* No object — stays in obj-wait */
    robot.In.Obj = false;
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_IDLE,
               "case24: should be IDLE when no object");
    ASSERT_BOOL(robot.Out.Vac, false,
                "case24: Vacuum OFF in IDLE");

    /* Object present — enters PICK */
    robot.In.Obj = true;
    case24_robot_pick_place_cyclic(&robot);
    ASSERT_INT(robot.S.State, S_PICK,
               "case24: should be PICK");
    ASSERT_BOOL(robot.Out.Vac, true,
                "case24: Vacuum ON in PICK");

    printf("  [PASS] case24 Input-Driven Tests\n");
    return true;
}
