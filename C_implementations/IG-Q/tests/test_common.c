#include "test_common.h"
#ifdef USE_COROUTINE
#include "../common/cr.h"

typedef struct {
    bool (*test)(void);
    bool passed;
} TestSession;

static void test_session_body(void *arg) {
    TestSession *session = arg;
    session->passed = session->test();
}
#endif

bool run_test_in_session(bool (*test)(void)) {
#ifdef USE_COROUTINE
    TestSession session = {test, false};
    sp_co_result_t result = cr_execute(test_session_body, &session, 16);
    if (result != SP_CO_OK) {
        printf("  [FAIL] Coroutine session error: %d\n", (int)result);
        return false;
    }
    return session.passed;
#else
    return test();
#endif
}

uint32_t g_mock_time_ms = 0;

void set_mock_time(uint32_t time_ms) {
    g_mock_time_ms = time_ms;
}

void advance_mock_time(uint32_t delta_ms) {
    g_mock_time_ms += delta_ms;
}

void reset_mock_time(void) {
    g_mock_time_ms = 0;
}

plc_time_t mock_time_provider(void) {
    return g_mock_time_ms;
}
