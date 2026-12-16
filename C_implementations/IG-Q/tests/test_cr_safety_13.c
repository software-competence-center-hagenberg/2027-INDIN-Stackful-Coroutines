/**
 * @file test_cr_safety_13.c
 * @brief Safety override tests for case13 — spindle lock
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case13_cnc_tool_change.h"

bool cr_test_safety_13(void)
{
    printf("Running case13 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    CNCToolChange_t cnc;
    case13_cnc_tool_change_init(&cnc);
    cnc.In.Unlock = true;
    cnc.In.Home = true;
    case13_cnc_tool_change_cyclic(&cnc);
    ASSERT_BOOL(cnc.Out.Arm, true,
                "case13: Arm ON in MOVING_TO_GRIP");

    /* Spindle locks */
    cnc.In.Unlock = false;
    case13_cnc_tool_change_cyclic(&cnc);  /* Safety override -> cr_pool_reset */
    ASSERT_BOOL(cnc.Out.Arm, false,
                "case13: Arm OFF after safety");
    ASSERT_BOOL(cnc.Out.Grip, false,
                "case13: Gripper OFF after safety");

    printf("  [PASS] case13 Safety Override Tests\n");
    return true;
}
