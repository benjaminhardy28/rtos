// Stub -- see string.h in this directory for why this needs to exist at
// all. The consumer here is flight/generated/rate_kernel.h, whose MATLAB
// Coder boilerplate unconditionally #includes <stdlib.h> even though
// rate_kernel.c uses no stdlib symbol at all (no malloc/free/abs/...,
// confirmed by grep -- consistent with the multirate branch's own
// "no malloc/free anywhere in the generated code" check). Generated C
// must not be patched, so the include has to resolve; nothing needs
// declaring.
#pragma once
