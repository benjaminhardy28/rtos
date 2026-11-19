// This toolchain's arm-none-eabi-gcc ships no libc (no newlib, no libc.a --
// confirmed by testing: stdint.h/stdbool.h/stddef.h resolve as GCC's own
// built-in freestanding headers, but string.h/stdio.h/inttypes.h don't
// exist at all). TinyUSB's common/tusb_common.h unconditionally includes
// this, so it has to exist; tusb_libc.c provides the four symbols it
// actually calls (memcpy/memset/memmove/strlen -- confirmed by grepping the
// vendored subset, not guessed).
#pragma once
#include <stddef.h>

void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
void *memmove(void *dst, const void *src, size_t n);
size_t strlen(const char *s);
