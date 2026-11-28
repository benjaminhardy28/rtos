#include "rate_demand_state.h"
#include "../include/os/mutex.h"
#include <string.h>

static os_mutex_t g_rate_demand_mutex;
static rate_demand_state_t g_rate_demand;

void rate_demand_state_init(void)
{
    os_mutex_init(&g_rate_demand_mutex);
    memset(&g_rate_demand, 0, sizeof(g_rate_demand));
}

void rate_demand_publish(const RateDemand *demand, RateStatus status,
                         uint64_t published_us)
{
    os_mutex_lock(&g_rate_demand_mutex);
    g_rate_demand.demand = *demand;
    g_rate_demand.status = status;
    g_rate_demand.published_us = published_us;
    g_rate_demand.sequence++;
    os_mutex_unlock(&g_rate_demand_mutex);
}

void rate_demand_read(rate_demand_state_t *out)
{
    os_mutex_lock(&g_rate_demand_mutex);
    *out = g_rate_demand;
    os_mutex_unlock(&g_rate_demand_mutex);
}
