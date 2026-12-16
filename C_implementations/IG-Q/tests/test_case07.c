#include "test_common.h"
#include "../examples/case07_silo_weighing.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case07_silo_weighing_cyclic(p) do { case07_silo_weighing_cyclic(p); TRACE_CASE_SAMPLE("07", (p)); } while (0)

bool test_case07_silo_weighing() {
    printf("Running Case #7: Silo Weighing System...\n");

    SiloWeighing_t silo;
    case07_silo_weighing_init(&silo);
    silo.Param.Tare = 10.0f;
    silo.Param.Target = 100.0f;

    // 1. Calculate Net Weight
    silo.In.LoadCell = 110.0f; // 110 - 10 = 100
    case07_silo_weighing_cyclic(&silo);
    ASSERT_REAL(silo.S.NetWeight, 100.0f, 0.01f, "Net weight calculation");
    ASSERT_BOOL(silo.Out.FillAlarm, true, "Fill alarm should trigger at target");

    // 2. Discharge logic
    silo.In.CmdDischarge = true;
    case07_silo_weighing_cyclic(&silo);
    ASSERT_BOOL(silo.Out.Discharge, true, "Discharge valve should open");

    // 3. Stop discharge when empty
    silo.In.LoadCell = 10.1f; // Net = 0.1
    case07_silo_weighing_cyclic(&silo);
    ASSERT_BOOL(silo.Out.Discharge, true, "Should still be open at 0.1");

    silo.In.LoadCell = 10.0f; // Net = 0.0
    case07_silo_weighing_cyclic(&silo);
    ASSERT_BOOL(silo.Out.Discharge, false, "Should close when net weight <= 0.1");

    // 4. Fill alarm clears when below target
    SiloWeighing_t silo2;
    case07_silo_weighing_init(&silo2);
    silo2.Param.Tare = 10.0f;
    silo2.Param.Target = 100.0f;
    silo2.In.LoadCell = 110.0f; // Net = 100
    case07_silo_weighing_cyclic(&silo2);
    ASSERT_BOOL(silo2.Out.FillAlarm, true, "Fill alarm should trigger");
    silo2.In.LoadCell = 105.0f; // Net = 95
    case07_silo_weighing_cyclic(&silo2);
    ASSERT_BOOL(silo2.Out.FillAlarm, false, "Fill alarm should clear when below target");

    // 5. Discharge command off -> valve closes
    silo2.In.LoadCell = 10.0f; // Net = 0
    silo2.In.CmdDischarge = false;
    case07_silo_weighing_cyclic(&silo2);
    ASSERT_BOOL(silo2.Out.Discharge, false, "Discharge valve should close when command is off");

    printf("  [PASS] Case #7\n");
    return true;
}


