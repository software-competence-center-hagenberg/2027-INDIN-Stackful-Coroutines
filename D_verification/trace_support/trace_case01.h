/* Opt-in observation of Case 01 scans; used by the existing test scenarios. */
#ifndef TRACE_CASE01_H
#define TRACE_CASE01_H

#include <stdio.h>
#include <stdlib.h>

static unsigned trace_case01_index;

static void trace_case01_reset(void)
{
    trace_case01_index = 0;
}

static void trace_case01_sample(const ConveyorBelt_t *belt)
{
    if (getenv("PLC_TRACE_CASE01") == NULL) return;
    printf("TRACE01,%u,%u,%d,%d,%d,%d,%d,%d,%d\n",
           trace_case01_index++, (unsigned)get_current_time(),
           (int)belt->In.StartBtn, (int)belt->In.StopBtn,
           (int)belt->In.JamSensor, (int)belt->In.EStop,
           (int)belt->Out.ConveyorMotor, (int)belt->Out.FaultLamp,
           (int)belt->S.State);
}

#endif
