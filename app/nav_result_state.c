#include "nav_result_state.h"
#include "../include/os/mutex.h"
#include <string.h>

static os_mutex_t g_nav_result_mutex;
static nav_result_state_t g_nav_result;

void nav_result_state_init(void)
{
    os_mutex_init(&g_nav_result_mutex);
    memset(&g_nav_result, 0, sizeof(g_nav_result));
}

void nav_result_publish(const NavResult *result, FlightError error,
                        uint64_t scheduled_us, uint64_t published_us)
{
    os_mutex_lock(&g_nav_result_mutex);
    g_nav_result.result = *result;
    g_nav_result.error = error;
    g_nav_result.scheduled_us = scheduled_us;
    g_nav_result.published_us = published_us;
    g_nav_result.sequence++;
    os_mutex_unlock(&g_nav_result_mutex);
}

void nav_result_read(nav_result_state_t *out)
{
    os_mutex_lock(&g_nav_result_mutex);
    *out = g_nav_result;
    os_mutex_unlock(&g_nav_result_mutex);
}
