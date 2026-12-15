/**
 * @file test_restart.c
 * @brief Test: re-enter sp_co_start to resume a suspended coroutine.
 *
 * Mirrors the cr_pool_run pattern:
 *   1. sp_co_start(pool, driver) — driver activates task, task yields
 *   2. Reset: pool->started=false, driver->state=READY (task stays SUSPENDED)
 *   3. sp_co_start(pool, driver) — driver resumes task at its yield point
 */

#include "sp_coroutine.h"
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#if defined(_MSC_VER) && defined(_WIN64)
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
    typedef struct { CONTEXT ctx; volatile int resume_value; } sp_jmp_buf[1];
#else
    #include <setjmp.h>
    typedef jmp_buf sp_jmp_buf;
#endif

struct sp_coroutine {
    sp_jmp_buf           context;
    int                  state;
    void (*func)(void*);
    void*                arg;
    struct sp_coroutine* caller;
    bool                 is_main;
    int                  frame_index;
};

struct sp_co_pool {
    struct sp_coroutine* coroutines;
    size_t               capacity;
    size_t               allocated;
    size_t               stack_size;
    struct sp_coroutine* current;
    sp_jmp_buf           main_context;
    bool                 started;
    sp_jmp_buf*          frame_contexts;
    struct sp_coroutine** frame_coroutine;
    volatile unsigned int** frame_sentinel;
};

static void pool_run_reset(sp_co_pool_handle_t pool, sp_co_handle_t driver) {
    struct sp_co_pool* p = (struct sp_co_pool*)pool;
    p->started = false;
    p->current = NULL;
    struct sp_coroutine* d = (struct sp_coroutine*)driver;
    d->state = 0;
    d->caller = NULL;
    d->is_main = false;
}

static int task_count = 0;
static sp_co_handle_t g_task = NULL;

static void task_func(void* arg) {
    sp_co_pool_handle_t pool = (sp_co_pool_handle_t)arg;
    task_count++;
    printf("  Task: run #%d (before yield)\n", task_count);
    sp_co_yield(pool);
    printf("  Task: run #%d (after yield)\n", task_count);
    sp_co_yield(pool);
    printf("  Task: run #%d (final)\n", task_count);
}

static void driver_func(void* arg) {
    sp_co_pool_handle_t pool = (sp_co_pool_handle_t)arg;
    sp_co_go(pool, g_task);
}

int main(void) {
    printf("Test: re-enter sp_co_start to resume suspended coroutine\n\n");

    sp_co_pool_handle_t pool = sp_co_create(5, 64 * 1024);
    if (!pool) { printf("FAIL: create\n"); return 1; }

    g_task = sp_co_add(pool, task_func, pool);
    sp_co_handle_t driver = sp_co_add(pool, driver_func, pool);

    printf("Scan 1: sp_co_start (first entry)\n");
    sp_co_start(pool, driver);
    printf("Scan 1 done. task_count=%d\n\n", task_count);

    printf("Scan 2: reset + sp_co_start (resume task)\n");
    pool_run_reset(pool, driver);
    sp_co_start(pool, driver);
    printf("Scan 2 done. task_count=%d\n\n", task_count);

    printf("Scan 3: reset + sp_co_start (resume task again)\n");
    pool_run_reset(pool, driver);
    sp_co_start(pool, driver);
    printf("Scan 3 done. task_count=%d\n\n", task_count);

    if (task_count == 3) {
        printf("PASS: task resumed correctly across 3 sp_co_start calls\n");
    } else {
        printf("FAIL: expected task_count=3, got %d\n", task_count);
    }

    sp_co_destroy(pool);
    return (task_count == 3) ? 0 : 1;
}
