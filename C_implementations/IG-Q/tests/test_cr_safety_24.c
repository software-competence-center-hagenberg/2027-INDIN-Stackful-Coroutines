/**
 * @file test_cr_safety_24.c
 * @brief Safety override tests for case24 — safety zone / joint limits
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case24_robot_pick_place.h"

bool cr_test_safety_24(void)
{
    printf("Running case24 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    /* Safety zone breach */
    {
        RobotPickPlace_t robot;
        case24_robot_pick_place_init(&robot);
        robot.In.SafetyZone = true;
        robot.In.Obj = true;
        case24_robot_pick_place_cyclic(&robot);  /* -> PICK */
        ASSERT_INT(robot.S.State, S_PICK,
                   "case24: should be PICK");
        ASSERT_BOOL(robot.Out.Vac, true,
                    "case24: Vacuum ON in PICK");

        robot.In.SafetyZone = false;
        case24_robot_pick_place_cyclic(&robot);  /* Safety override */
        ASSERT_BOOL(robot.Out.Vac, false,
                    "case24: Vacuum OFF on safety breach");

        robot.In.SafetyZone = true;
        robot.In.Obj = false;
        case24_robot_pick_place_cyclic(&robot);
        ASSERT_INT(robot.S.State, S_IDLE,
                   "case24: should be IDLE after safety recovery");
    }

    /* Joint limit triggered */
    {
        set_mock_time(100);
        RobotPickPlace_t robot;
        case24_robot_pick_place_init(&robot);
        robot.In.SafetyZone = true;
        robot.In.Obj = true;
        case24_robot_pick_place_cyclic(&robot);  /* -> PICK */
        ASSERT_INT(robot.S.State, S_PICK,
                   "case24 limit: should be PICK");

        robot.In.Lim[0] = true;
        case24_robot_pick_place_cyclic(&robot);  /* Safety override */
        ASSERT_BOOL(robot.Out.Vac, false,
                    "case24 limit: Vacuum OFF on limit trigger");

        robot.In.Lim[0] = false;
        robot.In.Obj = false;
        case24_robot_pick_place_cyclic(&robot);
        ASSERT_INT(robot.S.State, S_IDLE,
                   "case24 limit: should be IDLE after limit clears");
    }

    printf("  [PASS] case24 Safety Override Tests\n");
    return true;
}
