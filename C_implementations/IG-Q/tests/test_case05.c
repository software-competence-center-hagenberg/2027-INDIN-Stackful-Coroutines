#include "test_common.h"
#include "../examples/case05_automated_gate.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case05_automated_gate_cyclic(p) do { case05_automated_gate_cyclic(p); TRACE_CASE_SAMPLE("05", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case05_automated_gate() {
    printf("Running Case #5: Automated Gate...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    AutomatedGate_t gate;
    case05_automated_gate_init(&gate);
    gate.Param.TReversal = 1000;
    gate.In.PhotoCell = true; // Clear

    // 1. Open command
    gate.In.OpenBtn = true;
    case05_automated_gate_cyclic(&gate);
    ASSERT_BOOL(gate.Out.MotorOpen, true, "Should open gate");

    // 2. Close command (and limit not reached)
    gate.In.OpenBtn = false;
    gate.In.CloseBtn = true;
    case05_automated_gate_cyclic(&gate);
    ASSERT_BOOL(gate.Out.MotorClose, true, "Should close gate");

    // 3. Safety Reversal (Photocell broken while closing)
    gate.In.PhotoCell = false;
    case05_automated_gate_cyclic(&gate);
    ASSERT_BOOL(gate.Out.MotorClose, false, "Should stop closing on photocell break");

    // 4. Wait for reversal timeout
    advance_mock_time(1100);
    case05_automated_gate_cyclic(&gate);
    ASSERT_BOOL(gate.Out.MotorOpen, true, "Should automatically reopen after TReversal");

    // 5. Limit switch stops opening
    gate.In.LimitOpen = true;
    case05_automated_gate_cyclic(&gate);
    ASSERT_BOOL(gate.Out.MotorOpen, false, "Should stop opening at limit");
    gate.In.LimitOpen = false; // Reset for next tests

    // 6. Limit switch stops closing
    AutomatedGate_t gate2;
    case05_automated_gate_init(&gate2);
    gate2.Param.TReversal = 500;
    gate2.In.PhotoCell = true;
    gate2.In.CloseBtn = true;
    case05_automated_gate_cyclic(&gate2);
    gate2.In.LimitClose = true;
    case05_automated_gate_cyclic(&gate2);
    ASSERT_BOOL(gate2.Out.MotorClose, false, "Should stop closing at limit");

    // 7. Reversal state: both motors should be OFF during dwell period
    AutomatedGate_t gate3;
    case05_automated_gate_init(&gate3);
    gate3.Param.TReversal = 1000;
    gate3.In.PhotoCell = true;
    gate3.In.CloseBtn = true;
    case05_automated_gate_cyclic(&gate3); // Start closing
    gate3.In.PhotoCell = false;
    case05_automated_gate_cyclic(&gate3); // Trigger reversal
    advance_mock_time(500); // Mid-dwell
    case05_automated_gate_cyclic(&gate3);
    ASSERT_BOOL(gate3.Out.MotorOpen, false, "MotorOpen must be off during reversal dwell");
    ASSERT_BOOL(gate3.Out.MotorClose, false, "MotorClose must be off during reversal dwell");

    // 8. VehicleSen triggers gate opening (not just OpenBtn)
    AutomatedGate_t gate4;
    case05_automated_gate_init(&gate4);
    gate4.In.VehicleSen = true;
    gate4.In.OpenBtn = false; // Only VehicleSen, not button
    case05_automated_gate_cyclic(&gate4);
    ASSERT_BOOL(gate4.Out.MotorOpen, true, "MotorOpen should activate from VehicleSen");

    // 9. VehicleSen latches motor (OpenBtn release should NOT stop it when VehicleSen active)
    gate4.In.OpenBtn = false; // Explicitly confirm OpenBtn is false
    case05_automated_gate_cyclic(&gate4);
    ASSERT_BOOL(gate4.Out.MotorOpen, true, "MotorOpen should stay on when VehicleSen is active");

    // 10. LimitOpen stops VehicleSen-triggered motor
    gate4.In.LimitOpen = true;
    case05_automated_gate_cyclic(&gate4);
    ASSERT_BOOL(gate4.Out.MotorOpen, false, "MotorOpen should stop at LimitOpen (VehicleSen trigger)");

    // 11. Default switch case — corrupt state recovers to safe state
    gate.S.State = (GateState_t)999;
    case05_automated_gate_cyclic(&gate);
    ASSERT_INT(gate.S.State, S_NORMAL, "Should recover from invalid state to NORMAL");
    ASSERT_BOOL(gate.Out.MotorOpen, false, "MotorOpen must be OFF after state recovery");
    ASSERT_BOOL(gate.Out.MotorClose, false, "MotorClose must be OFF after state recovery");

    printf("  [PASS] Case #5\n");
    return true;
}


