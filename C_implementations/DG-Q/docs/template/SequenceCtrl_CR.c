/* Generic stackful-coroutine pattern. Reconstruct the header from field usage.
 * This is an abstract teaching example, not a retained machine implementation.
 * The host checks sequence_scan before resuming the task once per scan.
 * example_yield suspends the stackful task until its next scan. These are
 * abstract runtime hooks; adapt them to the prompt's coroutine library.
 * After abort, discard the suspended task and create a fresh one once abort
 * clears. Keep the instance alive throughout the task's lifetime.
 */
#include "sequence_example.h"

/* Re-read instance inputs after resumption; do not capture a Boolean argument. */
#define WAIT_UNTIL(co, condition) \
    do { while (!(condition)) { example_yield(co); } } while (0)
#define WAIT_NEXT_SCAN_UNTIL(co, condition) \
    do { example_yield(co); } while (!(condition))

void sequence_init(SequenceExample *self)
{
    if (self) {
        *self = (SequenceExample){0};
    }
}

/* The host calls this before every task slice, including suspended waits. */
bool sequence_scan(SequenceExample *self)
{
    if (!self) {
        return false;
    }
    if (self->In.abort) {
        self->Out = (SequenceOutputs){0};
        self->S.phase = PHASE_IDLE;
        return false; /* Host must discard the suspended continuation. */
    }
    return true;
}

void sequence_task(ExampleCoroutine *co, SequenceExample *self)
{
    if (!co || !self) {
        return;
    }
    while (true) {
        self->S.phase = PHASE_IDLE;
        WAIT_UNTIL(co, self->In.start);

        self->Out.request[0] = true;
        self->S.phase = PHASE_0;
        WAIT_NEXT_SCAN_UNTIL(co, self->In.ready[0]);
        self->Out.request[0] = false;

        self->Out.request[1] = true;
        self->S.phase = PHASE_1;
        WAIT_NEXT_SCAN_UNTIL(co, self->In.ready[1]);
        self->Out.request[1] = false;

        self->Out.request[2] = true;
        self->S.phase = PHASE_2;
        WAIT_NEXT_SCAN_UNTIL(co, self->In.ready[2]);
        self->Out.request[2] = false;

        self->S.phase = PHASE_IDLE;
        example_yield(co); /* A new cycle can start on the next scan. */
    }
}