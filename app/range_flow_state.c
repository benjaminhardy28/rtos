#include "range_flow_state.h"
#include "../include/os/mutex.h"
#include <string.h>

// written as seperate variables but require the same mutex to prevent race conditions on data sampling consistency
static os_mutex_t g_rf_mutex;
static range_sample_t g_range;
static flow_sample_t g_flow;

void range_flow_state_init(void)
{
    os_mutex_init(&g_rf_mutex);
    memset(&g_range, 0, sizeof(g_range));
    memset(&g_flow, 0, sizeof(g_flow));
}

void range_flow_publish_range(double value_m, uint32_t sequence, uint64_t capture_us, bool valid)
{
    range_sample_t s = {
        .value_m = value_m,
        .sequence = sequence,
        .capture_us = capture_us,
        .present = true,
        .valid = valid,
    };

    os_mutex_lock(&g_rf_mutex);
    g_range = s;
    os_mutex_unlock(&g_rf_mutex);
}

void range_flow_publish_flow(const double value_radps[2], uint32_t sequence, uint64_t capture_us, bool valid)
{
    flow_sample_t s = {
        .value_radps = { value_radps[0], value_radps[1] },
        .sequence = sequence,
        .capture_us = capture_us,
        .present = true,
        .valid = valid,
    };

    os_mutex_lock(&g_rf_mutex);
    g_flow = s;
    os_mutex_unlock(&g_rf_mutex);
}

void range_flow_read(range_sample_t *range_out, flow_sample_t *flow_out)
{
    os_mutex_lock(&g_rf_mutex);
    *range_out = g_range;
    *flow_out = g_flow;
    os_mutex_unlock(&g_rf_mutex);
}
