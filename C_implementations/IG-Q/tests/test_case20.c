#include "test_common.h"
#include "../examples/case20_car_wash.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case20_car_wash_cyclic(p) do { case20_car_wash_cyclic(p); TRACE_CASE_SAMPLE("20", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case20_car_wash() {
    printf("Running Case #20: Automatic Car Wash...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    CarWash_t wash;
    case20_car_wash_init(&wash);
    wash.Param.TWash = 3000;
    wash.Param.TDry = 3000;
    wash.In.Curtain = true; // Healthy

    // 1. IDLE -> ENTRY
    wash.In.Veh = true;
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_ENTRY, "Should transition to ENTRY");
    ASSERT_BOOL(wash.Out.Conv, true, "Conveyor should run");

    // 2. ENTRY -> WASH (natural: vehicle fully enters, sensor clears)
    wash.In.Veh = false; // Vehicle has moved into wash area
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_WASH, "Should transition to WASH when vehicle enters");
    ASSERT_BOOL(wash.Out.Spray, true, "Spray should be ON");
    ASSERT_BOOL(wash.Out.Conv, false, "Conveyor should stop");

    // 3. WASH -> DRY
    advance_mock_time(3100);
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_DRY, "Should transition to DRY");
    ASSERT_BOOL(wash.Out.Dry, true, "Dryer should be ON");
    ASSERT_BOOL(wash.Out.Spray, false, "Spray should be OFF in DRY");

    // 4. DRY -> EXIT
    advance_mock_time(3100);
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_EXIT, "Should transition to EXIT");
    ASSERT_BOOL(wash.Out.Conv, true, "Conveyor should run for exit");
    ASSERT_BOOL(wash.Out.Dry, false, "Dryer should be OFF in EXIT");

    // 5. EXIT -> IDLE (vehicle leaves)
    // Veh is already false from step 2
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_IDLE, "Should return to IDLE when vehicle leaves");
    ASSERT_BOOL(wash.Out.Conv, false, "Conveyor should stop in IDLE");

    // 6. Safety Curtain
    wash.In.Veh = true;
    case20_car_wash_cyclic(&wash); // Move to ENTRY
    wash.In.Curtain = false;
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_IDLE, "Should reset to IDLE on safety break");
    ASSERT_BOOL(wash.Out.Dry, false, "All outputs OFF");
    ASSERT_BOOL(wash.Out.Spray, false, "All outputs OFF");
    ASSERT_BOOL(wash.Out.Conv, false, "All outputs OFF");

    // 7. Default switch case — corrupt state recovers to safe state
    wash.S.State = (CarWashState_t)999;
    wash.In.Curtain = true;
    case20_car_wash_cyclic(&wash);
    ASSERT_INT(wash.S.State, S_IDLE, "Should recover from invalid state to IDLE");

    printf("  [PASS] Case #20\n");
    return true;
}


