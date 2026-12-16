/**
 * @file test_cr_persistence.c
 * @brief Tests for the persistent coroutine pool pattern
 *
 * Every instance owns an independent task within the active session pool.
 * Interleaving preserves inputs and locals; destroy a task before reinitializing.
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case01_conveyor_belt.h"
#include "../examples/case03_motor_stardelta.h"
#include "../examples/case12_batch_mixing.h"
#include "../examples/case16_oil_separator.h"

bool cr_test_persistence(void)
{
    printf("Running Persistent Pool & Instance Switching...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── case01: Conveyor Belt ──────────────────────────────────── */
    {
        ConveyorBelt_t a, b;

        case01_conveyor_belt_init(&a);
        a.Param.JamTimeout = 1000;
        a.In.EStop = true;
        a.In.StartBtn = true;
        a.In.JamSensor = false;
        case01_conveyor_belt_cyclic(&a);
        ASSERT_BOOL(a.Out.ConveyorMotor, true,
                    "case01 instance A: motor should be ON");

        /* Instance B has an independent task in the same session pool. */
        case01_conveyor_belt_init(&b);
        b.Param.JamTimeout = 1000;
        b.In.EStop = true;
        b.In.StartBtn = false;
        b.In.JamSensor = false;
        case01_conveyor_belt_cyclic(&b);
        ASSERT_BOOL(b.Out.ConveyorMotor, false,
                    "case01 instance B: motor OFF (StartBtn not pressed)");

        /* Reinitialization explicitly releases A's old context. */
        cr_destroy(&a.cr);
        case01_conveyor_belt_init(&a);
        a.In.EStop = true;
        a.In.StartBtn = false;
        case01_conveyor_belt_cyclic(&a);
        ASSERT_BOOL(a.Out.ConveyorMotor, false,
                    "case01 instance A re-inited: motor OFF");
        cr_destroy(&a.cr);
        cr_destroy(&b.cr);
    }

    /* ── case03: Motor Star-Delta ───────────────────────────────── */
    {
        MotorStarDelta_t x, y;

        case03_motor_stardelta_init(&x);
        x.Param.TStar = 1000;
        x.In.EStop = true;
        x.In.StartBtn = true;
        case03_motor_stardelta_cyclic(&x);
        ASSERT_BOOL(x.Out.MainCont, true,
                    "case03 instance X: MainCont ON");

        case03_motor_stardelta_init(&y);
        y.In.EStop = true;
        y.In.StartBtn = false;
        case03_motor_stardelta_cyclic(&y);
        ASSERT_BOOL(y.Out.MainCont, false,
                    "case03 instance Y: MainCont OFF (not started)");
        cr_destroy(&x.cr);
        cr_destroy(&y.cr);
    }

    /* ── case12: Batch Mixing ───────────────────────────────────── */
    {
        BatchMixing_t m1, m2;

        case12_batch_mixing_init(&m1);
        m1.Param.TMix = 5000;
        m1.In.Start = true;
        case12_batch_mixing_cyclic(&m1);
        ASSERT_BOOL(m1.Out.V1, true,
                    "case12 instance m1: V1 open after Start");

        case12_batch_mixing_init(&m2);
        m2.Param.TMix = 5000;
        m2.In.Start = false;
        case12_batch_mixing_cyclic(&m2);
        ASSERT_BOOL(m2.Out.V1, false,
                    "case12 instance m2: V1 closed (not started)");
        cr_destroy(&m1.cr);
        cr_destroy(&m2.cr);
    }

    /* ── case16: Oil Separator ──────────────────────────────────── */
    {
        OilSeparator_t o1, o2;

        case16_oil_separator_init(&o1);
        o1.Param.RampDuration = 60000;
        o1.In.Start = true;
        o1.In.Vib = 0.0f;
        o1.In.Speed = 3000.0f;
        set_mock_time(100);  /* non-zero so ramp timer starts */
        case16_oil_separator_cyclic(&o1);
        CR_ASSERT_REAL(o1.Out.Freq, 0.01f, 0.005f,
                       "case16 instance o1: Freq should be ~0.01 at ramp start");

        case16_oil_separator_init(&o2);
        o2.In.Start = false;
        o2.In.Vib = 0.0f;
        case16_oil_separator_cyclic(&o2);
        CR_ASSERT_REAL(o2.Out.Freq, 0.0f, 0.005f,
                       "case16 instance o2: Freq should be 0 (not started)");
        cr_destroy(&o1.cr);
        cr_destroy(&o2.cr);
    }

    printf("  [PASS] Persistent Pool & Instance Switching\n");
    return true;
}
