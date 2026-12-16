/**
 * @file test_cr_safety_20.c
 * @brief Safety override tests for case20 — curtain breach
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case20_car_wash.h"

bool cr_test_safety_20(void)
{
    printf("Running case20 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    CarWash_t wash;
    case20_car_wash_init(&wash);
    wash.Param.TWash = 1000;
    wash.Param.TDry = 500;
    wash.In.Curtain = true;
    wash.In.Veh = true;

    case20_car_wash_cyclic(&wash);
    ASSERT_BOOL(wash.Out.Conv, true,
                "case20: Conv ON when vehicle present");

    /* Curtain breach */
    wash.In.Curtain = false;
    case20_car_wash_cyclic(&wash);  /* Safety override -> cr_pool_reset, all OFF */
    ASSERT_BOOL(wash.Out.Conv, false, "case20: Conv OFF");
    ASSERT_BOOL(wash.Out.Spray, false, "case20: Spray OFF");
    ASSERT_BOOL(wash.Out.Dry, false, "case20: Dry OFF");

    /* Recover */
    wash.In.Curtain = true;
    wash.In.Veh = true;
    case20_car_wash_cyclic(&wash);
    ASSERT_BOOL(wash.Out.Conv, true,
                "case20: Conv ON after curtain recovery");

    printf("  [PASS] case20 Safety Override Tests\n");
    return true;
}
