#include "test_common.h"
#include "../examples/case06_pneumatic_cylinder.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case06_pneumatic_cylinder_cyclic(p) do { case06_pneumatic_cylinder_cyclic(p); TRACE_CASE_SAMPLE("06", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case06_pneumatic_cylinder() {
    printf("Running Case #6: Pneumatic Cylinder...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    PneumaticCylinder_t cyl;
    case06_pneumatic_cylinder_init(&cyl);
    cyl.Param.TTimeout = 2000;

    // 1. Extend command
    cyl.In.CmdExt = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_EXTENDING, "Should transition to EXTENDING");
    ASSERT_BOOL(cyl.Out.SolExt, true, "Solenoid Extend ON");

    // 2. Reach limit
    cyl.In.LimExt = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_IDLE, "Should return to IDLE on limit");

    // 3. Retract command
    cyl.In.CmdExt = false;
    cyl.In.CmdRet = true;
    cyl.In.LimExt = false;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_RETRACTING, "Should transition to RETRACTING");
    ASSERT_BOOL(cyl.Out.SolRet, true, "Solenoid Retract ON");

    // 4. Retract reaches limit
    cyl.In.LimRet = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_IDLE, "Should return to IDLE on retract limit");
    ASSERT_BOOL(cyl.Out.SolRet, false, "Solenoid Retract should be off");

    // 5. Timeout Fault during extend
    PneumaticCylinder_t cyl2;
    case06_pneumatic_cylinder_init(&cyl2);
    cyl2.Param.TTimeout = 2000;
    cyl2.In.CmdExt = true;
    case06_pneumatic_cylinder_cyclic(&cyl2); // Start extending
    advance_mock_time(2100);
    case06_pneumatic_cylinder_cyclic(&cyl2);
    ASSERT_INT(cyl2.S.State, S_FAULT, "Should transition to FAULT on timeout");
    ASSERT_BOOL(cyl2.Out.SolExt, false, "Outputs must be OFF in FAULT");
    ASSERT_BOOL(cyl2.Out.SolRet, false, "Both outputs must be OFF in FAULT");

    // 6. Timeout Fault during retract
    PneumaticCylinder_t cyl3;
    case06_pneumatic_cylinder_init(&cyl3);
    cyl3.Param.TTimeout = 2000;
    cyl3.In.CmdRet = true;
    case06_pneumatic_cylinder_cyclic(&cyl3); // Start retracting
    advance_mock_time(2100);
    case06_pneumatic_cylinder_cyclic(&cyl3);
    ASSERT_INT(cyl3.S.State, S_FAULT, "Should transition to FAULT on retract timeout");

    // 7. Default switch case — corrupt state recovers to safe state
    cyl.S.State = (CylinderState_t)999;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_IDLE, "Should recover from invalid state to IDLE");

    printf("  [PASS] Case #6\n");
    return true;
}


