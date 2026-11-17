#include <stdint.h>

// Brings SYSCLK up from the reset-default 16MHz HSI to 168MHz (HSE 8MHz + PLL).
// Real hardware only -- see clock.c for why this must never run under Renode.
void clock_init(void);
