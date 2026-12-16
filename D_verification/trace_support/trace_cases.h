/* Test-only scan observations. No controller or scenario behavior changes. */
#ifndef TRACE_CASES_H
#define TRACE_CASES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Each test includes its case header (and plc_time_t) before this file. */
plc_time_t get_current_time(void);

static unsigned trace_cases_index;
static unsigned char trace_cases_last_output[512];
static size_t trace_cases_last_output_size;

static void trace_cases_write_hex(const void *data, size_t size)
{
    const unsigned char *bytes = (const unsigned char *)data;
    for (size_t i = 0; i < size; ++i) printf("%02x", (unsigned)bytes[i]);
}

static void trace_cases_sample(const char *case_number, const void *inputs,
                               size_t input_size, const void *outputs,
                               size_t output_size)
{
    if (getenv("PLC_TRACE_CASES") == NULL) return;
    printf("TRACE,%s,%u,%u,", case_number, trace_cases_index++,
           (unsigned)get_current_time());
    trace_cases_write_hex(inputs, input_size);
    putchar(',');
    trace_cases_write_hex(outputs, output_size);
    putchar('\n');
    if (output_size <= sizeof(trace_cases_last_output)) {
        memcpy(trace_cases_last_output, outputs, output_size);
        trace_cases_last_output_size = output_size;
    }
}

static void trace_cases_final(const char *case_number, const void *inputs,
                              size_t input_size, const void *outputs,
                              size_t output_size)
{
    if (getenv("PLC_TRACE_CASES") == NULL) return;
    if (output_size == trace_cases_last_output_size &&
        memcmp(trace_cases_last_output, outputs, output_size) == 0) return;
    trace_cases_sample(case_number, inputs, input_size, outputs, output_size);
}

#define TRACE_CASE_SAMPLE(number, p) \
    trace_cases_sample(number, &(p)->In, sizeof((p)->In), \
                       &(p)->Out, sizeof((p)->Out))
#define TRACE_CASE_FINAL(number, p) \
    trace_cases_final(number, &(p)->In, sizeof((p)->In), \
                      &(p)->Out, sizeof((p)->Out))

#endif
