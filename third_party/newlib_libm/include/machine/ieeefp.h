// fdlibm.h requires __IEEE_BIG_ENDIAN or __IEEE_LITTLE_ENDIAN to be
// defined. Every board in this project is ARM Cortex-M, which is
// little-endian.
#pragma once
#define __IEEE_LITTLE_ENDIAN
