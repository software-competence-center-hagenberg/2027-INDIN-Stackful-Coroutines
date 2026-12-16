/* Generic cyclic state-machine pattern. Reconstruct the header from field usage.
 * This is an abstract teaching example, not a retained machine implementation.
 */
#include "sequence_example.h"

void sequence_init(SequenceExample *self)
{
    if (self) {
        *self = (SequenceExample){0};
    }
}

void sequence_cyclic(SequenceExample *self)
{
    if (!self) {
        return;
    }
    /* Check independent interruption conditions on every scan. */
    if (self->In.abort) {
        self->Out = (SequenceOutputs){0};
        self->S.phase = PHASE_IDLE;
        return;
    }

    switch (self->S.phase) {
    case PHASE_IDLE:
        if (self->In.start) {
            self->Out.request[0] = true;
            self->S.phase = PHASE_0;
        }
        break;
    case PHASE_0:
        if (self->In.ready[0]) {
            self->Out.request[0] = false;
            self->Out.request[1] = true;
            self->S.phase = PHASE_1;
        }
        break;
    case PHASE_1:
        if (self->In.ready[1]) {
            self->Out.request[1] = false;
            self->Out.request[2] = true;
            self->S.phase = PHASE_2;
        }
        break;
    case PHASE_2:
        if (self->In.ready[2]) {
            self->Out.request[2] = false;
            self->S.phase = PHASE_IDLE;
        }
        break;
    default:
        self->Out = (SequenceOutputs){0};
        self->S.phase = PHASE_IDLE;
        break;
    }
}