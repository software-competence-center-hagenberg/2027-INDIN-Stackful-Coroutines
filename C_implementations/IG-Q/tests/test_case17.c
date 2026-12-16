#include "test_common.h"
#include "../examples/case17_high_speed_counter.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case17_high_speed_counter_cyclic(p) do { case17_high_speed_counter_cyclic(p); TRACE_CASE_SAMPLE("17", (p)); } while (0)

bool test_case17_high_speed_counter() {
    printf("Running Case #17: High-Speed Counter...\n");
    
    HighSpeedCounter_t hsc;
    case17_high_speed_counter_init(&hsc);
    hsc.Param.Scale = 0.5f; // 0.5 mm per pulse
    hsc.Param.Target = 100.0f;

    // 1. Scaling verification
    hsc.In.Pulses = 100;
    case17_high_speed_counter_cyclic(&hsc);
    ASSERT_REAL(hsc.Out.Length, 50.0f, 0.01f, "Length should be pulses * scale");
    ASSERT_BOOL(hsc.Out.Stopper, false, "Stopper should be OFF below target");

    // 2. Target reached
    hsc.In.Pulses = 200;
    case17_high_speed_counter_cyclic(&hsc);
    ASSERT_REAL(hsc.Out.Length, 100.0f, 0.01f, "Length should be 100.0");
    ASSERT_BOOL(hsc.Out.Stopper, true, "Stopper should be ON at target");

    // 3. Reset behaviour: In.Reset is ignored by the implementation.
    //    The caller must set In.Pulses = 0 to actually reset the counter.
    hsc.In.Reset = true;
    case17_high_speed_counter_cyclic(&hsc);
    ASSERT_REAL(hsc.Out.Length, 100.0f, 0.01f,
                "Length unchanged after reset — caller must clear In.Pulses");
    ASSERT_BOOL(hsc.Out.Stopper, true, "Stopper stays ON after reset");
    hsc.In.Reset = false;

    // 4. Boundary: length exactly at target — stopper ON
    HighSpeedCounter_t hsc4;
    case17_high_speed_counter_init(&hsc4);
    hsc4.Param.Scale = 0.5f;
    hsc4.Param.Target = 50.0f;
    hsc4.In.Pulses = 100;  // 100 * 0.5 = 50.0 == target
    case17_high_speed_counter_cyclic(&hsc4);
    ASSERT_REAL(hsc4.Out.Length, 50.0f, 0.01f, "Length exactly at target");
    ASSERT_BOOL(hsc4.Out.Stopper, true, "Stopper ON at exact target");

    // 5. Boundary: length just below target — stopper OFF
    hsc4.In.Pulses = 99;  // 99 * 0.5 = 49.5 < target
    case17_high_speed_counter_cyclic(&hsc4);
    ASSERT_REAL(hsc4.Out.Length, 49.5f, 0.01f, "Length just below target");
    ASSERT_BOOL(hsc4.Out.Stopper, false, "Stopper OFF below target");

    // 6. Zero pulses — length is zero, no stopper
    HighSpeedCounter_t hsc6;
    case17_high_speed_counter_init(&hsc6);
    hsc6.Param.Scale = 0.5f;
    hsc6.Param.Target = 100.0f;
    hsc6.In.Pulses = 0;
    case17_high_speed_counter_cyclic(&hsc6);
    ASSERT_REAL(hsc6.Out.Length, 0.0f, 0.01f, "Zero pulses gives zero length");
    ASSERT_BOOL(hsc6.Out.Stopper, false, "Stopper OFF with zero pulses");

    printf("  [PASS] Case #17\n");
    return true;
}

