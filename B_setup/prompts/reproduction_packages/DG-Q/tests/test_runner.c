#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "test_common.h"

/* ── Test failure counter (see test_common.h) ──────────────────────
 * Defined once here; ASSERT_* increments it so a failure inside the
 * on_scan hook (which returns false to stop the loop) is not mistaken
 * for a normal "test finished" and silently reported as OK. */
int g_cr_fail_count = 0;

// Forward declarations of all test functions
bool test_case01_conveyor_belt();
bool test_case02_tank_level();
bool test_case03_motor_stardelta();
bool test_case04_traffic_light();
bool test_case05_automated_gate();
bool test_case06_pneumatic_cylinder();
bool test_case07_silo_weighing();
bool test_case08_boiler_level();
bool test_case09_packaging_machine();
bool test_case10_temperature_pid();
bool test_case11_bottle_filling();
bool test_case12_batch_mixing();
bool test_case13_cnc_tool_change();
bool test_case14_redundant_pump();
bool test_case15_escalator_control();
bool test_case16_oil_separator();
bool test_case17_high_speed_counter();
bool test_case18_elevator_control();
bool test_case19_hvac_ahu();
bool test_case20_car_wash();
bool test_case21_agv_docking();
bool test_case22_fire_alarm();
bool test_case23_asrs_crane();
bool test_case24_robot_pick_place();
bool test_case25_wind_turbine();

typedef struct {
    const char* name;
    bool (*func)();
} TestCase;

int main(int argc, char *argv[]) {
    (void)argv;
    if (argc != 1) {
        fprintf(stderr, "Usage: plc_test_runner\n");
        return 2;
    }

    TestCase tests[] = {
        {"Case #1: Conveyor Belt", test_case01_conveyor_belt},
        {"Case #2: Tank Level", test_case02_tank_level},
        {"Case #3: Motor Star-Delta", test_case03_motor_stardelta},
        {"Case #4: Traffic Light", test_case04_traffic_light},
        {"Case #5: Automated Gate", test_case05_automated_gate},
        {"Case #6: Pneumatic Cylinder", test_case06_pneumatic_cylinder},
        {"Case #7: Silo Weighing", test_case07_silo_weighing},
        {"Case #8: Boiler Level", test_case08_boiler_level},
        {"Case #9: Packaging Machine", test_case09_packaging_machine},
        {"Case #10: Temperature PID", test_case10_temperature_pid},
        {"Case #11: Bottle Filling", test_case11_bottle_filling},
        {"Case #12: Batch Mixing", test_case12_batch_mixing},
        {"Case #13: CNC Tool Change", test_case13_cnc_tool_change},
        {"Case #14: Redundant Pump", test_case14_redundant_pump},
        {"Case #15: Escalator Control", test_case15_escalator_control},
        {"Case #16: Oil Separator", test_case16_oil_separator},
        {"Case #17: High-Speed Counter", test_case17_high_speed_counter},
        {"Case #18: Elevator Control", test_case18_elevator_control},
        {"Case #19: HVAC AHU", test_case19_hvac_ahu},
        {"Case #20: Car Wash", test_case20_car_wash},
        {"Case #21: AGV Docking", test_case21_agv_docking},
        {"Case #22: Fire Alarm", test_case22_fire_alarm},
        {"Case #23: ASRS Crane", test_case23_asrs_crane},
        {"Case #24: Robot Pick & Place", test_case24_robot_pick_place},
        {"Case #25: Wind Turbine", test_case25_wind_turbine},
    };

    int total_tests = sizeof(tests) / sizeof(TestCase);

    /* ── Run tests ─────────────────────────────────────────────── */
    printf("=== PLC Examples Test Suite ===\n");
    int passed = 0;
    for (int i = 0; i < total_tests; i++) {
        reset_mock_time();
        cr_test_reset();
        printf("[%02d] %s ... ", i + 1, tests[i].name);
        fflush(stdout);
        bool ok = tests[i].func();
        /* A hook-level ASSERT failure returns false from the hook (to stop
         * the loop) but the test function may still return true; the
         * failure counter is the authoritative signal. */
        if (!cr_test_ok()) ok = false;
        if (ok) {
            printf("OK\n");
            passed++;
        } else {
            printf("  [FAIL]\n");
        }
        fflush(stdout);
    }
    printf("\nTest Summary: %d/%d passed\n", passed, total_tests);

    return (passed == total_tests) ? 0 : 1;
}
