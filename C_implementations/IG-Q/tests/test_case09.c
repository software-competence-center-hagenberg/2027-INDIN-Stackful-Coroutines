#include "test_common.h"
#include "../examples/case09_packaging_machine.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case09_packaging_machine_cyclic(p) do { case09_packaging_machine_cyclic(p); TRACE_CASE_SAMPLE("09", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case09_packaging_machine() {
    printf("Running Case #9: Packaging Machine...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    PackagingMachine_t pkg;
    case09_packaging_machine_init(&pkg);
    pkg.In.EStop = true; // Healthy

    // 1. IDLE -> LOADING
    pkg.In.Start = true;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_LOADING, "Should transition to LOADING");
    ASSERT_BOOL(pkg.Out.LoadAct, true, "Loader should be active");

    // 2. LOADING -> PACKING
    pkg.In.LoadSen = true;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_PACKING, "Should transition to PACKING");
    ASSERT_BOOL(pkg.Out.PackAct, true, "Packer should be active");

    // 3. PACKING -> SEALING
    pkg.In.PackSen = true;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_SEALING, "Should transition to SEALING");
    ASSERT_BOOL(pkg.Out.SealAct, true, "Sealer should be active");

    // 4. SEALING -> EJECTING (Timer based)
    advance_mock_time(2100);
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_EJECTING, "Should transition to EJECTING after timeout");
    ASSERT_BOOL(pkg.Out.EjectAct, true, "Ejector should be active");

    // 5. EJECTING -> IDLE (Timer-based eject, no longer uses SealSen)
    case09_packaging_machine_cyclic(&pkg);  // Timer initializes on first entry
    advance_mock_time(2100);
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_IDLE, "Should return to IDLE after eject timer");

    // 6. E-Stop during operation -> FAULT
    pkg.In.Start = true;
    case09_packaging_machine_cyclic(&pkg); // Move to LOADING
    pkg.In.EStop = false;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_FAULT, "Should transition to FAULT on E-Stop");
    ASSERT_BOOL(pkg.Out.LoadAct, false, "All actuators must be OFF");
    ASSERT_BOOL(pkg.Out.PackAct, false, "All actuators must be OFF");
    ASSERT_BOOL(pkg.Out.SealAct, false, "All actuators must be OFF");
    ASSERT_BOOL(pkg.Out.EjectAct, false, "All actuators must be OFF");

    // 7. Fault recovery: E-Stop released, Start released -> IDLE
    pkg.In.EStop = true;
    pkg.In.Start = false;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_IDLE, "Should return to IDLE after fault recovery");

    // 8. Full cycle: IDLE -> LOADING -> PACKING -> SEALING -> EJECTING -> IDLE
    PackagingMachine_t pkg2;
    case09_packaging_machine_init(&pkg2);
    pkg2.In.EStop = true;
    set_mock_time(0);

    pkg2.In.Start = true;
    case09_packaging_machine_cyclic(&pkg2);
    ASSERT_INT(pkg2.S.State, S_LOADING, "Full cycle: LOADING");

    pkg2.In.LoadSen = true;
    case09_packaging_machine_cyclic(&pkg2);
    ASSERT_INT(pkg2.S.State, S_PACKING, "Full cycle: PACKING");

    pkg2.In.PackSen = true;
    case09_packaging_machine_cyclic(&pkg2);
    ASSERT_INT(pkg2.S.State, S_SEALING, "Full cycle: SEALING");

    advance_mock_time(2100);
    case09_packaging_machine_cyclic(&pkg2);
    ASSERT_INT(pkg2.S.State, S_EJECTING, "Full cycle: EJECTING");

    // EJECTING -> IDLE (Timer-based)
    case09_packaging_machine_cyclic(&pkg2);  // Timer initializes on first entry
    advance_mock_time(2100);
    case09_packaging_machine_cyclic(&pkg2);
    ASSERT_INT(pkg2.S.State, S_IDLE, "Full cycle: back to IDLE");

    // 9. Default switch case — corrupt state recovers to safe state
    pkg.S.State = (PackagingState_t)999;
    pkg.In.EStop = true;
    case09_packaging_machine_cyclic(&pkg);
    ASSERT_INT(pkg.S.State, S_IDLE, "Should recover from invalid state to IDLE");

    printf("  [PASS] Case #9\n");
    return true;
}


