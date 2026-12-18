// Lock free SPSC queue tests: task side capacity and order semantics, then an
// ISR producer to task consumer soak over the software pended test interrupt.

#include "kernel_test.h"
#include "../../include/os/lfqueue.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

static os_spsc_queue_t g_lf;
static uint32_t g_lf_storage[8];
static volatile uint32_t g_lf_seq, g_lf_overflow;

// ISR HOOK

static void isr_lf_produce(void)
{
    uint32_t *slot = (uint32_t *)get_write_location(&g_lf);
    if (slot == NULL) {
        g_lf_overflow++;
    } else {
        *slot = g_lf_seq++;
        update_write_index(&g_lf);
    }
}

// TESTS

void kt_lfqueue_tests(void)
{
    kt_section(8, "lock-free SPSC queue");

    // Task side semantics on a private instance, capacity N holds N minus 1
    os_spsc_queue_t q;
    uint32_t st[4];
    kt_check(lfqueue_init(&q, st, sizeof(uint32_t), 4u) == 0, "lfqueue_init");
    kt_check(get_read_location(&q) == NULL, "empty reads NULL");
    for (uint32_t i = 0u; i < 3u; i++) {
        uint32_t *w = (uint32_t *)get_write_location(&q);
        kt_check(w != NULL, "write slot available");
        if (w) {
            *w = 100u + i;
            update_write_index(&q);
        }
    }
    kt_check(get_write_location(&q) == NULL, "full (capacity-1) writes NULL");
    bool order = true;
    for (uint32_t i = 0u; i < 3u; i++) {
        uint32_t *r = (uint32_t *)get_read_location(&q);
        if (!r || *r != 100u + i) {
            order = false;
        }
        if (r) {
            update_read_index(&q);
        }
    }
    kt_check(order, "SPSC order");

    // ISR producer to task consumer: 2000 interrupts write a sequence that
    // must arrive intact and in order with zero overflows
    kt_check(lfqueue_init(&g_lf, g_lf_storage, sizeof(uint32_t), 8u) == 0, "isr lfqueue_init");
    g_lf_seq = 0u;
    g_lf_overflow = 0u;
    g_kt_isr_count = 0u;
    kt_set_isr_hook(isr_lf_produce);
    uint32_t expected = 0u;
    bool intact = true;
    for (uint32_t i = 0u; i < 2000u; i++) {
        kt_trigger_test_irq();
        if ((i & 3u) == 3u) { // drain in bursts to exercise partial fills
            uint32_t *r;
            while ((r = (uint32_t *)get_read_location(&g_lf)) != NULL) {
                if (*r != expected++) {
                    intact = false;
                }
                update_read_index(&g_lf);
            }
        }
    }
    {
        uint32_t *r;
        while ((r = (uint32_t *)get_read_location(&g_lf)) != NULL) {
            if (*r != expected++) {
                intact = false;
            }
            update_read_index(&g_lf);
        }
    }
    kt_set_isr_hook(NULL);
    kt_check(g_kt_isr_count >= 2000u, "all test IRQs fired");
    kt_check(g_lf_overflow == 0u, "no overflow while drained");
    kt_check(intact && expected == 2000u, "ISR->task sequence intact");
}
