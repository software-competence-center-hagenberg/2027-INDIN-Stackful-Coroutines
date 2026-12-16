/**
 * @file test_cr_safety_21.c
 * @brief Safety override tests for case21 — dock lost while charging
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case21_agv_docking.h"

bool cr_test_safety_21(void)
{
    printf("Running case21 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    AGVDocking_t agv;
    case21_agv_docking_init(&agv);
    agv.In.Approach = true;
    case21_agv_docking_cyclic(&agv);  /* -> APPROACH */
    ASSERT_INT(agv.S.State, S_APPROACH,
               "case21: should be APPROACH");

    agv.In.Docked = true;
    case21_agv_docking_cyclic(&agv);  /* -> LOCKING */
    ASSERT_INT(agv.S.State, S_LOCKING,
               "case21: should be LOCKING");
    ASSERT_BOOL(agv.Out.Clamp, true,
                "case21: Clamp ON in LOCKING");

    agv.In.Contact = true;
    case21_agv_docking_cyclic(&agv);  /* -> CHARGING */
    ASSERT_INT(agv.S.State, S_CHARGING,
               "case21: should be CHARGING");
    ASSERT_BOOL(agv.Out.Charge, true,
                "case21: Charge ON");

    /* Dock lost while charging */
    agv.In.Docked = false;
    case21_agv_docking_cyclic(&agv);  /* Safety override */
    ASSERT_INT(agv.S.State, S_IDLE,
               "case21: should be IDLE when dock lost");
    ASSERT_BOOL(agv.Out.Clamp, false,
                "case21: Clamp OFF");
    ASSERT_BOOL(agv.Out.Charge, false,
                "case21: Charge OFF");

    printf("  [PASS] case21 Safety Override Tests\n");
    return true;
}
