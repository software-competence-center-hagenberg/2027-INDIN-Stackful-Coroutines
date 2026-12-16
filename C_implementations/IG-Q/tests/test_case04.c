#include "test_common.h"
#include "../examples/case04_traffic_light.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case04_traffic_light_cyclic(p) do { case04_traffic_light_cyclic(p); TRACE_CASE_SAMPLE("04", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case04_traffic_light() {
    printf("Running Case #4: Traffic Light...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    TrafficLight_t tl;
    case04_traffic_light_init(&tl);
    tl.Param.TGreen = 5000;
    tl.Param.TYellow = 2000;
    tl.Param.TRed = 5000;

    // 1. Initial State GREEN
    case04_traffic_light_cyclic(&tl);
    ASSERT_BOOL(tl.Out.LightGreen, true, "Should start GREEN");

    // 2. Pedestrian push (but too early — 0ms elapsed, need 15s min)
    tl.In.PedBtn = true;
    case04_traffic_light_cyclic(&tl);
    ASSERT_BOOL(tl.Out.LightGreen, true, "Should stay GREEN if min time not met");

    // 3. Advance time for Pedestrian priority
    advance_mock_time(16000); // Past 15s minimum
    case04_traffic_light_cyclic(&tl);
    ASSERT_INT(tl.S.State, S_YELLOW, "Should transition to YELLOW on PedBtn after 15s");

    // 4. Transition to RED
    advance_mock_time(2100);
    case04_traffic_light_cyclic(&tl);
    ASSERT_INT(tl.S.State, S_RED, "Should transition to RED");
    ASSERT_BOOL(tl.Out.PedWalk, true, "Pedestrian Walk should be ON");

    // 5. Normal timeout (no pedestrian) — full cycle GREEN -> YELLOW -> RED -> GREEN
    TrafficLight_t tl2;
    set_mock_time(0);  // Reset mock time before init
    case04_traffic_light_init(&tl2);
    tl2.Param.TGreen = 5000;
    tl2.Param.TYellow = 2000;
    tl2.Param.TRed = 3000;

    case04_traffic_light_cyclic(&tl2);
    ASSERT_BOOL(tl2.Out.LightGreen, true, "Should start GREEN");

    // Normal timeout (no pedestrian button)
    tl2.In.PedBtn = false;
    advance_mock_time(5100); // Past TGreen
    case04_traffic_light_cyclic(&tl2);
    ASSERT_INT(tl2.S.State, S_YELLOW, "Should transition to YELLOW on normal timeout");

    advance_mock_time(2100); // Past TYellow
    case04_traffic_light_cyclic(&tl2);
    ASSERT_INT(tl2.S.State, S_RED, "Should transition to RED");

    advance_mock_time(3100); // Past TRed
    case04_traffic_light_cyclic(&tl2);
    ASSERT_INT(tl2.S.State, S_GREEN, "Should transition back to GREEN");
    ASSERT_BOOL(tl2.Out.LightGreen, true, "Green should be ON");
    ASSERT_BOOL(tl2.Out.PedWalk, false, "Pedestrian Walk should be OFF in GREEN");

    // 6. Default switch case — corrupt state recovers to safe state
    tl.S.State = (TrafficState_t)999;
    /* The recovery check remains, but its forced state is not an input trace. */
#undef case04_traffic_light_cyclic
    case04_traffic_light_cyclic(&tl);
    ASSERT_INT(tl.S.State, S_GREEN, "Should recover from invalid state to GREEN");

    printf("  [PASS] Case #4\n");
    return true;
}


