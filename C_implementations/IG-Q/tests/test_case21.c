#include "test_common.h"
#include "../examples/case21_agv_docking.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case21_agv_docking_cyclic(p) do { case21_agv_docking_cyclic(p); TRACE_CASE_SAMPLE("21", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case21_agv_docking() {
    printf("Running Case #21: AGV Docking Station...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    AGVDocking_t agv;
    case21_agv_docking_init(&agv);

    // 1. IDLE -> APPROACH
    agv.In.Approach = true;
    case21_agv_docking_cyclic(&agv);
    ASSERT_INT(agv.S.State, S_APPROACH, "Should transition to APPROACH");
    ASSERT_BOOL(agv.Out.SlowDown, true, "Should signal slow down");

    // 2. APPROACH -> LOCKING
    agv.In.Docked = true;
    case21_agv_docking_cyclic(&agv);
    ASSERT_INT(agv.S.State, S_LOCKING, "Should transition to LOCKING");
    ASSERT_BOOL(agv.Out.Clamp, true, "Should activate clamp");

    // 3. LOCKING -> CHARGING
    agv.In.Contact = true;
    case21_agv_docking_cyclic(&agv);
    ASSERT_INT(agv.S.State, S_CHARGING, "Should transition to CHARGING");
    ASSERT_BOOL(agv.Out.Charge, true, "Should activate charger");

    // 4. Safety: Lost dock contact during charging
    agv.In.Docked = false;
    case21_agv_docking_cyclic(&agv);
    ASSERT_INT(agv.S.State, S_IDLE, "Should return to IDLE if dock contact lost");
    ASSERT_BOOL(agv.Out.Charge, false, "Charger must be OFF");

    // 5. Stable charging: verify outputs while AGV is charging
    AGVDocking_t agv2;
    case21_agv_docking_init(&agv2);
    agv2.In.Approach = true;
    case21_agv_docking_cyclic(&agv2);          // -> S_APPROACH
    agv2.In.Docked = true;
    case21_agv_docking_cyclic(&agv2);          // -> S_LOCKING
    agv2.In.Contact = true;
    case21_agv_docking_cyclic(&agv2);          // -> S_CHARGING
    ASSERT_INT(agv2.S.State, S_CHARGING, "Should be in CHARGING state");
    ASSERT_BOOL(agv2.Out.Charge, true, "Charger must be ON while charging");
    ASSERT_BOOL(agv2.Out.Clamp, true, "Clamp must be ON while charging");
    ASSERT_BOOL(agv2.Out.SlowDown, false, "SlowDown must be OFF while charging");

    // 6. Full undock cycle: IDLE -> APPROACH -> LOCKING -> CHARGING -> dock lost -> IDLE
    AGVDocking_t agv3;
    case21_agv_docking_init(&agv3);
    agv3.In.Approach = true;
    case21_agv_docking_cyclic(&agv3);
    ASSERT_INT(agv3.S.State, S_APPROACH, "Full cycle: APPROACH");
    agv3.In.Docked = true;
    case21_agv_docking_cyclic(&agv3);
    ASSERT_INT(agv3.S.State, S_LOCKING, "Full cycle: LOCKING");
    agv3.In.Contact = true;
    case21_agv_docking_cyclic(&agv3);
    ASSERT_INT(agv3.S.State, S_CHARGING, "Full cycle: CHARGING");
    // AGV leaves — dock contact lost
    agv3.In.Docked = false;
    case21_agv_docking_cyclic(&agv3);
    ASSERT_INT(agv3.S.State, S_IDLE, "Full cycle: back to IDLE on dock loss");
    ASSERT_BOOL(agv3.Out.Charge, false, "Charger must be OFF after undock");
    ASSERT_BOOL(agv3.Out.Clamp, false, "Clamp must release after undock");
    ASSERT_BOOL(agv3.Out.SlowDown, false, "SlowDown must be OFF after undock");

    // 7. Default switch case — corrupt state recovers to safe state
    agv.S.State = (AGVDockingState_t)999;
    agv.Out.Clamp = true;
    agv.Out.Charge = true;
    agv.Out.SlowDown = true;
    case21_agv_docking_cyclic(&agv);
    ASSERT_INT(agv.S.State, S_IDLE, "Should recover from invalid state to IDLE");
    ASSERT_BOOL(agv.Out.Clamp, false, "Clamp must be OFF after state recovery");
    ASSERT_BOOL(agv.Out.Charge, false, "Charger must be OFF after state recovery");

    printf("  [PASS] Case #21\n");
    return true;
}

