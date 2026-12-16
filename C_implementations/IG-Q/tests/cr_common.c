/**
 * @file cr_common.c
 * @brief Test runner for coroutine-specific tests
 *
 * Each test function returns true on pass, false on failure.
 * The runner iterates over the registered tests and prints a summary.
 *
 * Note: Many case headers define unscoped enum constants (S_IDLE,
 * S_FAULT, etc.) in the global namespace, so each per-case test
 * file must be in its own translation unit.  This runner aggregates
 * them by forward declaration.
 */

#include <stdio.h>
#include <stdbool.h>
#include "cr_common.h"

/* ── Forward declarations ──────────────────────────────────────────── */
/* Category: Persistence */
bool cr_test_persistence(void);
bool cr_test_runtime(void);
bool cr_test_session(void);

/* Category: Reactive */
bool cr_test_reactive(void);

/* Category: Timer edge cases */
bool cr_test_timer_edge_01(void);
bool cr_test_timer_edge_03(void);
bool cr_test_timer_edge_06(void);
bool cr_test_timer_edge_11(void);
bool cr_test_timer_edge_24(void);

/* Category: Safety overrides */
bool cr_test_safety_01(void);
bool cr_test_safety_03(void);
bool cr_test_safety_09(void);
bool cr_test_safety_13(void);
bool cr_test_safety_20(void);
bool cr_test_safety_21(void);
bool cr_test_safety_24(void);

/* Category: Full cycle completion */
bool cr_test_full_cycle_09(void);
bool cr_test_full_cycle_12(void);
bool cr_test_full_cycle_20(void);
bool cr_test_full_cycle_24(void);

typedef struct {
    const char *name;
    bool (*func)(void);
} CrTestCase;

int main(void)
{
    printf("=== Coroutine-Specific Test Suite ===\n");

    CrTestCase tests[] = {
        /* Persistence */
        {"Persistent pool & instance switching",  cr_test_persistence},
        {"Retained stacks, reset and timer wrap", cr_test_runtime},

        /* Reactive */
        {"Reactive (non-sequential) cases",       cr_test_reactive},

        /* Timer edge cases */
        {"Timer edge case01 (jam timeout)",       cr_test_timer_edge_01},
        {"Timer edge case03 (star-delta)",        cr_test_timer_edge_03},
        {"Timer edge case06 (cylinder timeout)",  cr_test_timer_edge_06},
        {"Timer edge case11 (fill timeout)",      cr_test_timer_edge_11},
        {"Timer edge case24 (pick/place dwell)",  cr_test_timer_edge_24},

        /* Safety overrides */
        {"Safety case01 (E-Stop / StopBtn)",      cr_test_safety_01},
        {"Safety case03 (E-Stop / Overload)",     cr_test_safety_03},
        {"Safety case09 (E-Stop during PACKING)", cr_test_safety_09},
        {"Safety case13 (spindle lock)",          cr_test_safety_13},
        {"Safety case20 (curtain breach)",        cr_test_safety_20},
        {"Safety case21 (dock lost)",             cr_test_safety_21},
        {"Safety case24 (safety zone / limits)",  cr_test_safety_24},

        /* Full cycle completion */
        {"Full cycle case09 (packaging)",         cr_test_full_cycle_09},
        {"Full cycle case12 (batch mixing)",      cr_test_full_cycle_12},
        {"Full cycle case20 (car wash)",          cr_test_full_cycle_20},
        {"Full cycle case24 (robot pick/place)",  cr_test_full_cycle_24},
    };

    int total = sizeof(tests) / sizeof(tests[0]);
    int passed = 0;

    for (int i = 0; i < total; i++) {
        reset_mock_time();
        if (run_test_in_session(tests[i].func)) {
            passed++;
        } else {
            printf("  [FAIL] %s\n", tests[i].name);
        }
    }

    /* Session lifecycle checks must run outside an already active session. */
    ++total;
    if (cr_test_session()) ++passed;
    else printf("  [FAIL] Coroutine session lifecycle\n");

    printf("\nCoroutine Test Summary: %d/%d passed\n", passed, total);
    return (passed == total) ? 0 : 1;
}
