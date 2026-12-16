#include "test_common.h"
#include "../examples/case01_conveyor_belt.h"
#include "../common/plc_utils.h"
#include "../../../D_verification/trace_support/trace_case01.h"

static void traced_case01_cyclic(ConveyorBelt_t *belt) {
    case01_conveyor_belt_cyclic(belt);
    trace_case01_sample(belt);
}

// Forward declaration of the provider
plc_time_t mock_time_provider(void);

bool test_case01_conveyor_belt() {
    trace_case01_reset();
    printf("Running Case #1: Conveyor Belt...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(0);

    ConveyorBelt_t belt;
    case01_conveyor_belt_init(&belt);
    belt.Param.JamTimeout = 1000;
    belt.S.State = S_IDLE;
    belt.In.EStop = true; // Healthy

    // 1. Start the conveyor
    belt.In.StartBtn = true;
    belt.In.JamSensor = false;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "Should transition to RUNNING on Start");
    ASSERT_BOOL(belt.Out.ConveyorMotor, true, "Motor should be ON");

    // 2. Normal running (StartBtn released)
    belt.In.StartBtn = false;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "Should stay in RUNNING");
    ASSERT_BOOL(belt.Out.ConveyorMotor, true, "Motor should stay ON");

    // 3. Stop button
    belt.In.StopBtn = true;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_IDLE, "Should return to IDLE on Stop");
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "Motor should be OFF on Stop");
    belt.In.StopBtn = false;

    // 4. Jam occurs -> grace period
    belt.In.StartBtn = true;
    traced_case01_cyclic(&belt); // Start
    belt.In.StartBtn = false;
    belt.In.JamSensor = true;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "Should still be RUNNING during jam grace period");

    // 5. Advance time to trigger jam timeout -> FAULT
    advance_mock_time(1100);
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_FAULT, "Should transition to FAULT after jam timeout");
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "Motor should be OFF in FAULT");
    ASSERT_BOOL(belt.Out.FaultLamp, true, "Fault lamp should be ON");

    // 6. Reset from fault
    belt.In.JamSensor = false;
    belt.In.StartBtn = true;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_IDLE, "Should transition back to IDLE after reset");
    ASSERT_BOOL(belt.Out.FaultLamp, false, "Fault lamp should be OFF");

    // 7. Emergency Stop
    belt.In.StartBtn = true;
    traced_case01_cyclic(&belt); // Start
    belt.In.EStop = false; // Trigger E-Stop
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_IDLE, "Should be in IDLE on E-Stop");
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "Motor must be OFF on E-Stop");

    // 8. E-Stop recovery: conveyor should restart normally after E-Stop clears
    belt.In.EStop = true; // Clear E-Stop
    belt.In.StartBtn = true;
    traced_case01_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "Should restart after E-Stop recovery");
    ASSERT_BOOL(belt.Out.ConveyorMotor, true, "Motor should be ON after E-Stop recovery");

    // 9. Default switch case — corrupt state recovers to safe state
    belt.S.State = (ConveyorState_t)999;
    belt.In.EStop = true;
    belt.In.StopBtn = false;
    /* Keep this recovery assertion, but it is outside input-only equivalence. */
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_IDLE, "Should recover from invalid state to IDLE");

    printf("  [PASS] Case #1\n");
    return true;
}


