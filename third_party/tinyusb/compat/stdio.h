// Stub -- see string.h in this directory for why this needs to exist at
// all. tusb_common.h includes <stdio.h> unconditionally, but with
// CFG_TUSB_DEBUG left undefined (bsp/stm32f405/tusb_config.h), every call
// that would need it (snprintf, inside tusb_debug.h's tu_lookup_find) is
// compiled out entirely -- confirmed by checking tusb_debug.h's own
// #if CFG_TUSB_DEBUG guard, not assumed. Empty on purpose: if some other
// code path does need a real declaration, the compiler will say so with an
// implicit-declaration error naming exactly what's missing.
#pragma once
