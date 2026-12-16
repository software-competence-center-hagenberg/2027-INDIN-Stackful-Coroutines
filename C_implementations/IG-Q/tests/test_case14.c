#include "test_common.h"
#include "../examples/case14_redundant_pump.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case14_redundant_pump_cyclic(p) do { case14_redundant_pump_cyclic(p); TRACE_CASE_SAMPLE("14", (p)); } while (0)

bool test_case14_redundant_pump() {
    printf("Running Case #14: Redundant Pump Control...\n");

    RedundantPump_t pumps;
    case14_redundant_pump_init(&pumps);
    pumps.Param.Threshold = 5.0f;
    pumps.S.LeadPump = 1; // P1 is lead

    // 1. Pressure low -> P1 runs (lead)
    pumps.In.Press = 4.0f;
    pumps.In.P1_Fault = false;
    pumps.In.P2_Fault = false;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P1, true, "Lead pump P1 should run");
    ASSERT_BOOL(pumps.Out.P2, false, "Standby pump P2 should be off");

    // 2. P1 Fault -> P2 takes over immediately
    pumps.In.P1_Fault = true;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P1, false, "Faulty P1 should stop");
    ASSERT_BOOL(pumps.Out.P2, true, "P2 should take over immediately");

    // 3. Pressure recovered -> both off, lead rotates
    pumps.In.P1_Fault = false;
    pumps.In.P2_Fault = false;
    pumps.In.Press = 6.0f;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P1, false, "P1 should stay off");
    ASSERT_BOOL(pumps.Out.P2, false, "P2 should stop on pressure recovery");
    ASSERT_INT(pumps.S.LeadPump, 2, "Lead should rotate to P2 after demand falls");

    // 4. Next demand -> P2 runs (new lead)
    pumps.In.Press = 4.0f;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P2, true, "P2 should be the new lead");
    ASSERT_BOOL(pumps.Out.P1, false, "P1 should be standby");

    // 5. P2 Fault while lead -> P1 takes over
    pumps.In.P2_Fault = true;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P1, true, "P1 should take over when P2 faults");
    ASSERT_BOOL(pumps.Out.P2, false, "Faulty P2 should stop");

    // 6. Both pumps faulted -> both off
    pumps.In.P1_Fault = true;
    case14_redundant_pump_cyclic(&pumps);
    ASSERT_BOOL(pumps.Out.P1, false, "P1 should be off (both faulted)");
    ASSERT_BOOL(pumps.Out.P2, false, "P2 should be off (both faulted)");

    printf("  [PASS] Case #14\n");
    return true;
}


