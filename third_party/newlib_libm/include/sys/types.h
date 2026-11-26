// Minimal <sys/types.h>. fdlibm.h only needs __int32_t/__uint32_t from
// it, not the real BSD type zoo, and this toolchain has no real
// sys/types.h at all, same situation as the other shims in this tree.
#pragma once
#include <stdint.h>

typedef int32_t  __int32_t;
typedef uint32_t __uint32_t;
