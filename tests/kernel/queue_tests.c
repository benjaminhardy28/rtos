// Queue tests: FIFO order, blocking recv woken by send, and blocking send on
// a full queue released by a delayed recv. Jobs run on the HIGH worker.

#include "kernel_test.h"
#include "../../include/os/queue.h"
#include "../../include/os/tick.h"
#include <stdint.h>
#include <stdbool.h>

static os_queue_t g_q;
static uint32_t g_q_storage[4];
static volatile uint32_t g_flag, g_q_val;

// JOBS

static void job_q_recv_block(void)
{
    uint32_t v;
    os_queue_recv(&g_q, &v);
    g_q_val = v;
    g_flag = 1u;
}

static void job_q_recv_delayed(void)
{
    uint32_t v;
    os_delay_ticks(3);
    os_queue_recv(&g_q, &v);
    g_q_val = v;
}

// TESTS

void kt_queue_tests(void)
{
    kt_section(7, "queue");

    kt_check(os_queue_init(&g_q, g_q_storage, sizeof(uint32_t), 4u) == 0, "queue_init");

    // FIFO order through a full fill and drain
    for (uint32_t i = 1u; i <= 4u; i++) {
        kt_check(os_queue_send(&g_q, &i) == 0, "send into space");
    }
    bool fifo = true;
    for (uint32_t i = 1u; i <= 4u; i++) {
        uint32_t v = 0u;
        os_queue_recv(&g_q, &v);
        if (v != i) {
            fifo = false;
        }
    }
    kt_check(fifo, "FIFO order");

    // Blocking recv: worker blocks on empty queue, our send must wake it
    g_flag = 0u;
    g_q_val = 0u;
    kt_start_high(job_q_recv_block);
    os_delay_ticks(2);
    kt_check(g_flag == 0u, "recv blocked on empty");
    uint32_t msg = 0xAB5417DEu;
    os_queue_send(&g_q, &msg);
    kt_check(g_flag == 1u && g_q_val == msg, "send woke blocked recv with the message");
    kt_wait_high();

    // Blocking send: fill the queue then send one more. It must block until
    // the delayed worker drains a slot about 3 ticks later.
    for (uint32_t i = 10u; i < 14u; i++) {
        os_queue_send(&g_q, &i);
    }
    kt_start_high(job_q_recv_delayed);
    uint32_t t0 = kt_us_now();
    uint32_t extra = 14u;
    os_queue_send(&g_q, &extra); // full, blocks until the worker's recv
    uint32_t blocked_us = kt_us_now() - t0;
    kt_wait_high();
    kt_check(blocked_us >= 2000u, "send blocked on full queue");
    kt_check(g_q_val == 10u, "worker drained the oldest message");
    bool order = true;
    for (uint32_t i = 11u; i <= 14u; i++) {
        uint32_t v = 0u;
        os_queue_recv(&g_q, &v);
        if (v != i) {
            order = false;
        }
    }
    kt_check(order, "order preserved across blocking send");
}
