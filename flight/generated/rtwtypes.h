// Minimal stand-in for MATLAB Coder's real rtwtypes.h, which this
// exported tree can't actually build anyway -- it #includes tmwtypes.h,
// which #includes mwstdint.h, which doesn't exist outside a full MATLAB
// install. rate_kernel.c/.h use zero MATLAB Coder typedefs (confirmed by
// grep, no _T-suffixed names anywhere), just plain float/int/unsigned,
// so there's nothing real to vendor here.
#pragma once
#include <stdint.h>
#include <stdbool.h>
