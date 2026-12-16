/**
 * @file test_cr_full_cycle_20.c
 * @brief Input-driven test for case20 — Car Wash Station
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case20_car_wash.h"

bool cr_test_full_cycle_20(void)
{
    printf("Running case20 Input-Driven Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    CarWash_t wash;
    case20_car_wash_init(&wash);
    wash.Param.TWash = 1000;
    wash.Param.TDry = 500;
    wash.In.Curtain = true;

    /* No vehicle — stays in vehicle-wait */
    wash.In.Veh = false;
    case20_car_wash_cyclic(&wash);
    ASSERT_BOOL(wash.Out.Conv, false,
                "case20: Conv OFF when no vehicle");
    ASSERT_BOOL(wash.Out.Spray, false,
                "case20: Spray OFF when no vehicle");

    /* Vehicle present — enters ENTRY */
    wash.In.Veh = true;
    case20_car_wash_cyclic(&wash);
    ASSERT_BOOL(wash.Out.Conv, true,
                "case20: Conv ON in ENTRY");

    printf("  [PASS] case20 Input-Driven Tests\n");
    return true;
}
