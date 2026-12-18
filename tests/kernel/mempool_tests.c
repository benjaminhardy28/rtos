// Mempool tests: accounting, block distinctness and overlap, exhaustion,
// and free pointer validation for misaligned or out of range pointers.

// include/os/mempool.h is an empty stub on this branch, the real API is
// kernel/mempool.h

#include "kernel_test.h"
#include "../../kernel/mempool.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

void kt_mempool_tests(void)
{
    kt_section(9, "mempool");

    static uint8_t buf[4u * 32u] __attribute__((aligned(8)));
    os_mempool_t pool;
    void *blocks[4];

    os_mempool_init(&pool, buf, 32u, 4u);
    kt_check(pool.free_count == 4u, "init free_count");

    bool uniq = true;
    for (uint32_t i = 0u; i < 4u; i++) {
        blocks[i] = os_mempool_alloc(&pool);
        kt_check(blocks[i] != NULL, "alloc");
        for (uint32_t j = 0u; j < i; j++) {
            if (blocks[i] == blocks[j]) {
                uniq = false;
            }
        }
        if (blocks[i]) {
            // no memset in the freestanding build so use a byte loop
            uint8_t *p = (uint8_t *)blocks[i];
            for (uint32_t j = 0u; j < 32u; j++) {
                p[j] = (uint8_t)(0xA0u + i);
            }
        }
    }
    kt_check(uniq, "blocks distinct");
    kt_check(os_mempool_alloc(&pool) == NULL, "exhausted returns NULL");

    bool pattern = true;
    for (uint32_t i = 0u; i < 4u; i++) {
        uint8_t *p = (uint8_t *)blocks[i];
        for (uint32_t j = 0u; j < 32u; j++) {
            if (p[j] != (uint8_t)(0xA0u + i)) {
                pattern = false;
            }
        }
    }
    kt_check(pattern, "no block overlap (patterns intact)");

    kt_check(os_mempool_free(&pool, buf + 1) == -1, "misaligned free rejected");
    kt_check(os_mempool_free(&pool, buf + sizeof(buf)) == -1, "out-of-range free rejected");
    for (uint32_t i = 0u; i < 4u; i++) {
        kt_check(os_mempool_free(&pool, blocks[i]) == 0, "free");
    }
    kt_check(pool.free_count == 4u, "free_count restored");
    kt_check(os_mempool_alloc(&pool) != NULL, "alloc after refill");
}
