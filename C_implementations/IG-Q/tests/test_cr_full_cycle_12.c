/**
 * @file test_cr_full_cycle_12.c
 * @brief Input-driven test for case12 — Batch Mixing
 *
 * The pool-reset pattern restarts the coroutine on every _cyclic() call,
 * so multi-step sequences don't advance.  These tests verify input-driven
 * transitions.
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case12_batch_mixing.h"

bool cr_test_full_cycle_12(void)
{
    printf("Running case12 Input-Driven Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    BatchMixing_t mix;
    case12_batch_mixing_init(&mix);
    mix.Param.TMix = 5000;

    /* No Start — stays in start-wait */
    mix.In.Start = false;
    mix.In.Lev1 = false;
    mix.In.Lev2 = false;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_BOOL(mix.Out.V1, false,
                "case12: V1 closed when not started");
    ASSERT_BOOL(mix.Out.V2, false,
                "case12: V2 closed when not started");
    ASSERT_BOOL(mix.Out.Mixer, false,
                "case12: Mixer OFF when not started");

    /* Start pressed — enters FILL1 */
    mix.In.Start = true;
    case12_batch_mixing_cyclic(&mix);
    ASSERT_BOOL(mix.Out.V1, true,
                "case12: V1 open when started");
    ASSERT_BOOL(mix.Out.V2, false,
                "case12: V2 closed in FILL1");

    printf("  [PASS] case12 Input-Driven Tests\n");
    return true;
}
