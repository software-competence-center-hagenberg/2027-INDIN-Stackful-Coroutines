/**
 * @file main.c
 * @brief Minimal driver for the case00 blinker demo.
 *
 * Runs the blinker for a fixed number of mock-time scans and checks that
 * the LED turns on and toggles. Builds and behaves identically for the
 * step-chain (case00_blinker.c) and coroutine (case00_blinker_cr.c)
 * variants — only the linked implementation differs (USE_COROUTINE).
 *
 * This file is a test driver only; it is deliberately NOT part of the
 * metric-measured file set (the metrics pipeline measures case00_blinker.c
 * and case00_blinker_cr.c).
 */
#include <stdio.h>
#include <stdbool.h>
#include "case00_blinker.h"

#define SCAN_MS   10
#define SCANS     200   /* 2 s of mock time at 10 ms scan rate */

static uint32_t g_mock_time_ms = 0;

static plc_time_t mock_time_provider(void) {
    return g_mock_time_ms;
}

static void run_demo(void *arg) {
    set_time_provider(mock_time_provider);
    g_mock_time_ms = 0;

    Blinker_t blink;
    case00_blinker_init(&blink);

    bool saw_on = false;
    bool saw_off_after_on = false;
    bool prev_led = blink.Out.Led;

    for (int i = 0; i < SCANS; i++) {
        case00_blinker_cyclic(&blink);
        g_mock_time_ms += SCAN_MS;

        if (blink.Out.Led) saw_on = true;
        if (saw_on && !blink.Out.Led) saw_off_after_on = true;
        (void)prev_led;
        prev_led = blink.Out.Led;
    }

    printf("case00 blinker demo: %d scans, LED on=%d, toggled off after on=%d\n",
           SCANS, (int)saw_on, (int)saw_off_after_on);

    if (!saw_on || !saw_off_after_on) {
        printf("FAIL: blinker did not toggle as expected\n");
        return;
    }
    printf("PASS\n");
    *(int *)arg = 0;
}

int main(void) {
    int status = 1;
#ifdef USE_COROUTINE
    /* Keep the original backend's frames alive across all cyclic scans. */
    sp_co_result_t result = cr_execute(run_demo, &status, 1);
    if (result != SP_CO_OK) {
        fprintf(stderr, "Coroutine session failed: %d\n", (int)result);
        return 1;
    }
#else
    run_demo(&status);
#endif
    return status;
}
