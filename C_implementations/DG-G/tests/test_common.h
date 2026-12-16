#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "../common/plc_types.h"

// Global mock time for all tests
extern uint32_t g_mock_time_ms;
void set_mock_time(uint32_t time_ms);
void advance_mock_time(uint32_t delta_ms);
void reset_mock_time(void);

// Mock time provider (returns g_mock_time_ms)
plc_time_t mock_time_provider(void);

/* ── Test failure tracking ─────────────────────────────────────────────
 * The on_scan hook returns false both when the test finishes normally and
 * when an assertion fails, so "return false" alone cannot distinguish the
 * two. Every ASSERT_* therefore records the failure here; the test function
 * returns true only if this counter is still zero. */
extern int g_cr_fail_count;

static inline void cr_test_reset(void) { g_cr_fail_count = 0; }
static inline bool cr_test_ok(void) { return g_cr_fail_count == 0; }

/* Assertion macros for clean test reporting.
 * On failure: record it and abort the hook (return false = stop the loop). */
#define ASSERT_BOOL(actual, expected, msg) \
    if ((actual) != (expected)) { \
        g_cr_fail_count++; \
        printf("  [FAIL] %s: Expected %s, got %s\n", msg, (expected) ? "TRUE" : "FALSE", (actual) ? "TRUE" : "FALSE"); \
        return false; \
    }

#define ASSERT_REAL(actual, expected, epsilon, msg) \
    if ((actual) < (expected) - (epsilon) || (actual) > (expected) + (epsilon)) { \
        g_cr_fail_count++; \
        printf("  [FAIL] %s: Expected %f, got %f\n", msg, (double)expected, (double)actual); \
        return false; \
    }

#define ASSERT_INT(actual, expected, msg) \
    if ((actual) != (expected)) { \
        g_cr_fail_count++; \
        printf("  [FAIL] %s: Expected %d, got %d\n", msg, (int)expected, (int)actual); \
        return false; \
    }

#endif // TEST_COMMON_H