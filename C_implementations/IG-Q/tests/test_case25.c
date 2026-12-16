#include "test_common.h"
#include "../examples/case25_wind_turbine.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case25_wind_turbine_cyclic(p) do { case25_wind_turbine_cyclic(p); TRACE_CASE_SAMPLE("25", (p)); } while (0)

bool test_case25_wind_turbine() {
    printf("Running Case #25: Wind Turbine...\n");

    WindTurbine_t wt;
    case25_wind_turbine_init(&wt);
    wt.Param.RatedSpd = 12.0f;
    wt.Param.StormLimit = 25.0f;
    wt.Param.Kp_Yaw = 0.5f;

    // 1. Yaw Control — Normal direction
    wt.In.WindDir = 90.0f;
    wt.In.YawPos = 0.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_BOOL(wt.Out.Yaw != 0.0f, true, "Yaw motor should correct direction");

    // 2. Yaw Control — Angle wrapping (CRITICAL: must take shortest path)
    //    Wind at 350°, yaw at 10°: shortest correction is -20° (counter-clockwise)
    //    NOT +340° (clockwise the long way around)
    wt.In.WindDir = 350.0f;
    wt.In.YawPos = 10.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_BOOL(wt.Out.Yaw < 0.0f, true, "Yaw should turn counter-clockwise (shortest path, 20° not 340°)");

    // 3. Yaw Control — Opposite wrapping
    //    Wind at 10°, yaw at 350°: shortest correction is +20° (clockwise)
    wt.In.WindDir = 10.0f;
    wt.In.YawPos = 350.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_BOOL(wt.Out.Yaw > 0.0f, true, "Yaw should turn clockwise (shortest path, 20° not 340°)");

    // 4. Pitch Control (Below Rated Speed)
    wt.In.WindSpd = 8.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_REAL(wt.Out.Pitch, 0.0f, 0.01f, "Pitch should be 0 below rated speed");

    // 5. Pitch Control (Above Rated Speed)
    wt.In.WindSpd = 15.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_BOOL(wt.Out.Pitch > 0.0f, true, "Pitch should increase above rated speed");

    // 6. Storm Mode
    wt.In.WindSpd = 30.0f;
    case25_wind_turbine_cyclic(&wt);
    ASSERT_REAL(wt.Out.Pitch, 90.0f, 0.01f, "Pitch must be 90 on storm");
    ASSERT_BOOL(wt.Out.Brake, true, "Brake must engage on storm");
    ASSERT_REAL(wt.Out.Yaw, 0.0f, 0.01f, "Yaw must stop on storm");

    // 7. Exact boundary: WindSpd == RatedSpd (12.0) -> pitch should be 0 (not above rated)
    WindTurbine_t wt2;
    case25_wind_turbine_init(&wt2);
    wt2.Param.RatedSpd = 12.0f;
    wt2.Param.StormLimit = 25.0f;
    wt2.Param.Kp_Yaw = 0.5f;
    wt2.In.WindSpd = 12.0f; // Exactly at rated speed
    case25_wind_turbine_cyclic(&wt2);
    ASSERT_REAL(wt2.Out.Pitch, 0.0f, 0.01f, "Pitch should be 0 at exact RatedSpd boundary");

    // 8. Exact boundary: WindSpd == StormLimit (25.0) -> should NOT trigger storm mode
    wt2.In.WindSpd = 25.0f; // Exactly at storm limit
    case25_wind_turbine_cyclic(&wt2);
    ASSERT_REAL(wt2.Out.Pitch, 90.0f, 0.01f, "Pitch should be 90 at StormLimit (max pitch)");
    ASSERT_BOOL(wt2.Out.Brake, false, "Brake should NOT engage at exact StormLimit (strict >)");

    printf("  [PASS] Case #25\n");
    return true;
}


