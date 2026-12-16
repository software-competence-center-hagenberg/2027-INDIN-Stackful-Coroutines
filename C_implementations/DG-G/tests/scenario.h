/** @file scenario.h
 *  @brief Shared setup for hook-driven functional scenarios.
 */
#ifndef SCENARIO_H
#define SCENARIO_H
#include "test_common.h"
#include "../common/plc_utils.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#include <stddef.h>
#include <stdlib.h>

#ifndef SCENARIO_TEST_SETUP
#define SCENARIO_TEST_SETUP(inst, function) ((void)0)
#endif
#define DEFINE_CASE_TEST(number, function, Type, expected_step, final_check) \
static unsigned long long trace_values_[128]; \
static size_t trace_count_; \
static bool scenario_scan_hook_(cr_t *cr) { \
    bool keep = test_scan_hook(cr); \
    Type *sample = (Type *)cr_inst(cr); \
    const unsigned char *bytes = (const unsigned char *)&sample->Out; \
    unsigned long long hash = 1469598103934665603ULL; \
    for (size_t i = 0; i < sizeof(sample->Out); ++i) { hash ^= bytes[i]; hash *= 1099511628211ULL; } \
    if (trace_count_ < 128u && (trace_count_ == 0u || trace_values_[trace_count_ - 1u] != hash)) \
        trace_values_[trace_count_++] = hash; \
    return keep; \
} \
static void trace_observer_(cr_t *cr) { \
    TRACE_CASE_SAMPLE(#number, (Type *)cr_inst(cr)); \
} \
bool test_##function(void) { \
    Type inst; \
    set_time_provider(mock_time_provider); \
    set_mock_time(0u); \
    cr_test_reset(); \
    function##_init(&inst); \
    SCENARIO_TEST_SETUP(inst, function); \
    g_test_step = 0; \
    trace_count_ = 0u; \
    inst.cr.on_scan = scenario_scan_hook_; \
    inst.cr.trace_scan = trace_observer_; \
    cr_run_scheduler(&inst.cr, (void (*)(void *))function##_cyclic); \
    bool ok = cr_test_ok() && g_test_step == (expected_step) && \
              inst.cr.scan_count < 100000u && (final_check); \
    if (!ok) { \
        printf("  [FAIL] %s: step=%d scans=%zu failures=%d\n", #function, \
               g_test_step, inst.cr.scan_count, g_cr_fail_count); \
    } \
    if (getenv("PLC_TRACE") != NULL) { \
        printf("TRACE %s", #function); \
        for (size_t i = 0; i < trace_count_; ++i) printf(" %016llx", trace_values_[i]); \
        printf("\n"); \
    } \
    cr_destroy(&inst.cr); \
    set_time_provider(NULL); \
    return ok; \
}
#endif
