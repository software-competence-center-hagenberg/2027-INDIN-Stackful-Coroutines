/**
 * @file test_cr_reactive.c
 * @brief Tests for reactive (non-sequential) coroutine cases
 *
 * These cases have no FSM states and no multi-step sequences.
 * Each _cyclic() call executes the coroutine once, producing
 * outputs based on current inputs.  The tests verify that
 * repeated calls produce consistent, correct results.
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case02_tank_level.h"
#include "../examples/case07_silo_weighing.h"
#include "../examples/case10_temperature_pid.h"
#include "../examples/case14_redundant_pump.h"
#include "../examples/case17_high_speed_counter.h"
#include "../examples/case22_fire_alarm.h"
#include "../examples/case25_wind_turbine.h"

bool cr_test_reactive(void)
{
    printf("Running Reactive (Non-Sequential) Cases...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    /* ── case02: Tank Level — multi-scan consistency ────────────── */
    {
        TankLevel_t tank;
        case02_tank_level_init(&tank);
        tank.Param.LowSet = 20.0f;
        tank.Param.HighSet = 80.0f;
        tank.Param.CritHigh = 95.0f;

        /* Multiple scans at the same input — output should be stable */
        tank.In.LevelSensor = 15.0f;
        case02_tank_level_cyclic(&tank);
        bool first = tank.Out.Pump;
        case02_tank_level_cyclic(&tank);
        ASSERT_BOOL(tank.Out.Pump, first,
                    "case02: pump state stable across scans at same input");
        ASSERT_BOOL(tank.Out.Pump, true,
                    "case02: pump ON below LowSet");

        /* Change input */
        tank.In.LevelSensor = 85.0f;
        case02_tank_level_cyclic(&tank);
        ASSERT_BOOL(tank.Out.Pump, false,
                    "case02: pump OFF above HighSet");

        /* Critical high */
        tank.In.LevelSensor = 96.0f;
        case02_tank_level_cyclic(&tank);
        ASSERT_BOOL(tank.Out.OverflowAlarm, true,
                    "case02: overflow alarm at CritHigh");
        ASSERT_BOOL(tank.Out.Pump, false,
                    "case02: pump OFF on overflow");
    }

    /* ── case07: Silo Weighing ──────────────────────────────────── */
    {
        SiloWeighing_t silo;
        case07_silo_weighing_init(&silo);
        silo.Param.Tare = 100.0f;
        silo.Param.Target = 1000.0f;

        /* Below target — no alarm */
        silo.In.LoadCell = 500.0f;
        silo.In.CmdDischarge = true;
        case07_silo_weighing_cyclic(&silo);
        ASSERT_BOOL(silo.Out.FillAlarm, false,
                    "case07: no fill alarm below target");
        ASSERT_BOOL(silo.Out.Discharge, true,
                    "case07: discharge ON when net > 0.1");

        /* At target — alarm */
        silo.In.LoadCell = 1100.0f;  /* net = 1000 */
        case07_silo_weighing_cyclic(&silo);
        ASSERT_BOOL(silo.Out.FillAlarm, true,
                    "case07: fill alarm at target");

        /* Below tare — net weight ~ 0, discharge OFF */
        silo.In.LoadCell = 100.0f;  /* net = 0 */
        case07_silo_weighing_cyclic(&silo);
        ASSERT_BOOL(silo.Out.Discharge, false,
                    "case07: discharge OFF when net weight <= 0.1");
    }

    /* ── case10: Temperature PID ────────────────────────────────── */
    {
        TemperaturePID_t pid;
        case10_temperature_pid_init(&pid);
        pid.Param.SetPoint = 100.0f;
        pid.Param.Kp = 2.0f;
        pid.Param.Ki = 0.0f;  /* disable integral for predictable test */
        pid.Param.Kd = 0.0f;
        pid.Param.SampleTime = 0.1f;
        pid.Param.MaxTemp = 150.0f;

        /* Low temp — heater should be high */
        pid.In.Temp = 50.0f;
        case10_temperature_pid_cyclic(&pid);
        CR_ASSERT_REAL(pid.Out.HeaterPWM, 100.0f, 1.0f,
                       "case10: heater PWM high at low temp");

        /* At setpoint — heater should be ~0 */
        pid.In.Temp = 100.0f;
        case10_temperature_pid_cyclic(&pid);
        CR_ASSERT_REAL(pid.Out.HeaterPWM, 0.0f, 5.0f,
                       "case10: heater PWM low at setpoint");

        /* Safety override — temp >= MaxTemp */
        pid.In.Temp = 150.0f;
        case10_temperature_pid_cyclic(&pid);
        CR_ASSERT_REAL(pid.Out.HeaterPWM, 0.0f, 0.01f,
                       "case10: heater PWM forced to 0 at MaxTemp");
    }

    /* ── case14: Redundant Pump — lead-lag rotation ─────────────── */
    {
        RedundantPump_t pump;
        case14_redundant_pump_init(&pump);
        pump.Param.Threshold = 5.0f;

        /* Pressure below threshold — pump needed */
        pump.In.Press = 3.0f;
        pump.In.P1_Fault = false;
        pump.In.P2_Fault = false;
        case14_redundant_pump_cyclic(&pump);
        ASSERT_BOOL(pump.Out.P1, true,
                    "case14: P1 (lead) ON when pressure low");
        ASSERT_BOOL(pump.Out.P2, false,
                    "case14: P2 (standby) OFF when P1 healthy");

        /* Pressure above threshold — no pump needed */
        pump.In.Press = 7.0f;
        case14_redundant_pump_cyclic(&pump);
        ASSERT_BOOL(pump.Out.P1, false,
                    "case14: P1 OFF when pressure OK");
        ASSERT_BOOL(pump.Out.P2, false,
                    "case14: P2 OFF when pressure OK");

        /* Lead-lag rotation — pressure drops again */
        pump.In.Press = 3.0f;
        case14_redundant_pump_cyclic(&pump);
        ASSERT_BOOL(pump.Out.P2, true,
                    "case14: P2 should be lead after rotation");
        ASSERT_BOOL(pump.Out.P1, false,
                    "case14: P1 should be standby after rotation");
    }

    /* ── case17: High-Speed Counter ─────────────────────────────── */
    {
        HighSpeedCounter_t hsc;
        case17_high_speed_counter_init(&hsc);
        hsc.Param.Scale = 1.5f;
        hsc.Param.Target = 1000.0f;

        hsc.In.Pulses = 500;
        case17_high_speed_counter_cyclic(&hsc);
        CR_ASSERT_REAL(hsc.Out.Length, 750.0f, 0.01f,
                       "case17: length = pulses * scale");
        ASSERT_BOOL(hsc.Out.Stopper, false,
                    "case17: stopper OFF below target");

        hsc.In.Pulses = 700;
        case17_high_speed_counter_cyclic(&hsc);
        CR_ASSERT_REAL(hsc.Out.Length, 1050.0f, 0.01f,
                       "case17: length exceeds target");
        ASSERT_BOOL(hsc.Out.Stopper, true,
                    "case17: stopper ON at/above target");
    }

    /* ── case22: Fire Alarm ─────────────────────────────────────── */
    {
        FireAlarm_t fa;
        case22_fire_alarm_init(&fa);

        /* No fire — nothing active */
        for (int i = 0; i < 5; i++) {
            fa.In.Smoke[i] = false;
            fa.In.Heat[i] = false;
        }
        case22_fire_alarm_cyclic(&fa);
        ASSERT_BOOL(fa.Out.Siren, false,
                    "case22: siren OFF when no fire");
        ASSERT_BOOL(fa.Out.Doors, false,
                    "case22: doors OFF when no fire");

        /* Fire in zone 2 */
        fa.In.Smoke[2] = true;
        fa.In.Heat[2] = true;
        case22_fire_alarm_cyclic(&fa);
        ASSERT_BOOL(fa.Out.Siren, true,
                    "case22: siren ON when fire confirmed");
        ASSERT_BOOL(fa.Out.Doors, true,
                    "case22: doors ON (unlock) when fire");
        ASSERT_BOOL(fa.Out.HVAC_Off, true,
                    "case22: HVAC OFF when fire");

        /* Smoke alone — no fire confirmed */
        fa.In.Smoke[2] = true;
        fa.In.Heat[2] = false;
        case22_fire_alarm_cyclic(&fa);
        ASSERT_BOOL(fa.Out.Siren, true,
                    "case22: siren latched after fire");

        /* Reset */
        fa.In.Reset = true;
        case22_fire_alarm_cyclic(&fa);
        ASSERT_BOOL(fa.Out.Siren, false,
                    "case22: siren OFF after reset");
    }

    /* ── case25: Wind Turbine ───────────────────────────────────── */
    {
        WindTurbine_t turbine;
        case25_wind_turbine_init(&turbine);
        turbine.Param.RatedSpd = 12.0f;
        turbine.Param.StormLimit = 25.0f;
        turbine.Param.Kp_Yaw = 0.1f;

        /* Low wind — no pitch, no brake */
        turbine.In.WindSpd = 8.0f;
        turbine.In.WindDir = 90.0f;
        turbine.In.YawPos = 85.0f;
        case25_wind_turbine_cyclic(&turbine);
        CR_ASSERT_REAL(turbine.Out.Pitch, 0.0f, 0.01f,
                       "case25: pitch 0 below rated speed");
        ASSERT_BOOL(turbine.Out.Brake, false,
                    "case25: brake OFF at normal wind");
        CR_ASSERT_REAL(turbine.Out.Yaw, 0.5f, 0.01f,
                       "case25: yaw proportional to angle diff");

        /* Between rated and storm — pitch ramps */
        turbine.In.WindSpd = 18.5f;  /* midpoint */
        case25_wind_turbine_cyclic(&turbine);
        CR_ASSERT_REAL(turbine.Out.Pitch, 45.0f, 1.0f,
                       "case25: pitch ~45 at midpoint wind speed");

        /* Storm — full feather + brake */
        turbine.In.WindSpd = 30.0f;
        case25_wind_turbine_cyclic(&turbine);
        CR_ASSERT_REAL(turbine.Out.Pitch, 90.0f, 0.01f,
                       "case25: pitch 90 in storm");
        ASSERT_BOOL(turbine.Out.Brake, true,
                    "case25: brake ON in storm");
        CR_ASSERT_REAL(turbine.Out.Yaw, 0.0f, 0.01f,
                       "case25: yaw 0 in storm");
    }

    printf("  [PASS] Reactive (Non-Sequential) Cases\n");
    return true;
}
