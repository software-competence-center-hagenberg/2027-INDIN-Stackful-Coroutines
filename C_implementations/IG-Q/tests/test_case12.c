#include "test_common.h"
#include "../examples/case12_batch_mixing.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case12_batch_mixing_cyclic(p) do { case12_batch_mixing_cyclic(p); TRACE_CASE_SAMPLE("12", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case12_batch_mixing() {
    printf("Running Case #12: Batch Mixing Process...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    BatchMixing_t mix;
    case12_batch_mixing_init(&mix);
    mix.Param.TMix = 5000;  // Override default 60s for faster testing

    // 1. Initial state is S4_IDLE — nothing runs until Start is pressed
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S4_IDLE, "Should start in IDLE");
    ASSERT_BOOL(mix.Out.V1, false, "Valve 1 should be closed in IDLE");
    ASSERT_BOOL(mix.Out.V2, false, "Valve 2 should be closed in IDLE");
    ASSERT_BOOL(mix.Out.Mixer, false, "Mixer should be off in IDLE");

    // 1b. Press Start to begin Fill 1
    mix.In.Start = true;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S1_FILL1, "Should transition to FILL 1 on Start");
    ASSERT_BOOL(mix.Out.V1, true, "Valve 1 should open first");
    ASSERT_BOOL(mix.Out.V2, false, "Valve 2 should be closed");
    ASSERT_BOOL(mix.Out.Mixer, false, "Mixer should be off during fill");

    // 2. Fill 1 done -> Fill 2
    mix.In.Lev1 = true;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S2_FILL2, "Should transition to FILL 2");
    ASSERT_BOOL(mix.Out.V1, false, "Valve 1 should close");
    ASSERT_BOOL(mix.Out.V2, true, "Valve 2 should open");

    // 3. Fill 2 done -> Mixing
    mix.In.Lev2 = true;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S3_MIX, "Should transition to MIXING");
    ASSERT_BOOL(mix.Out.Mixer, true, "Mixer should start");
    ASSERT_BOOL(mix.Out.V1, false, "Valve 1 must be off during mixing");
    ASSERT_BOOL(mix.Out.V2, false, "Valve 2 must be off during mixing");

    // 4. Mixing timeout -> IDLE
    advance_mock_time(5100);
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S4_IDLE, "Should transition to IDLE after mixing");
    ASSERT_BOOL(mix.Out.Mixer, false, "Mixer should stop");

    // 5. Interlock: Mixer must be OFF when any fill valve is active
    mix.S.State = S1_FILL1;
    mix.Out.Mixer = true; // Pretend mixer is on
    mix.In.Lev1 = false;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_BOOL(mix.Out.Mixer, false, "Mixer must be OFF when V1 is active (interlock)");

    // 6. RESTART: After S4_IDLE, pressing In_Start should begin a new cycle.
    mix.In.Start = true;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S1_FILL1, "Should restart batch on In_Start from IDLE");
    ASSERT_BOOL(mix.Out.V1, true, "Valve 1 should open on restart");
    ASSERT_BOOL(mix.Out.V2, false, "Valve 2 should be closed on restart");
    ASSERT_BOOL(mix.Out.Mixer, false, "Mixer should be off during fill");
    mix.In.Start = false;

    // 7. Default switch case — corrupt state recovers to safe state
    mix.S.State = (MixingState_t)999;
    mix.In.Start = false;
    /* The recovery check remains, but its forced state is not an input trace. */
#undef case12_batch_mixing_cyclic
    case12_batch_mixing_cyclic(&mix);
    ASSERT_INT(mix.S.State, S4_IDLE, "Should recover from invalid state to S4_IDLE");

    printf("  [PASS] Case #12\n");
    return true;
}


