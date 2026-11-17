// RCC (Reset and Clock Control) bring-up for real STM32F405 silicon: HSE 8MHz
// crystal -> PLL -> 168MHz SYSCLK, the chip's rated max. (Reset default is the
// 16MHz HSI, same as F411.) Unlike bsp/stm32f411/clock.c this uses the vendored
// CMSIS device header's register structs/bit defines (third_party/
// cmsis_device_f4/include/stm32f405xx.h) instead of hand-rolled addresses --
// the header didn't exist in the tree when the F411 port was written.
#include "clock.h"
#include "stm32f4xx.h"

// SYSCLK = ((HSE / PLLM) * PLLN) / PLLP = ((8MHz / 8) * 336) / 2 = 168MHz.
// PLLM=8 brings the VCO input to 1MHz (ST-recommended 1-2MHz for jitter).
// PLLQ=7 gives 48MHz for USB OTG FS if it's ever enabled -- unused today,
// but unlike the F411 port's arbitrary PLLQ this one is actually legal for USB.
#define PLLM 8u
#define PLLN 336u
#define PLLQ 7u
// PLLP field encodes (PLLP/2 - 1); 0 == /2
#define PLLP_DIV2 0u

void clock_init(void)
{
  // Flash must be able to keep up with 168MHz fetches before we switch SYSCLK
  // to the PLL -- 5 wait states at 2.7-3.6V (RM0090 Table 10).
  FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_5WS;

  // On F405 PWR_CR.VOS is a single bit (unlike the F411's 2-bit field) and
  // its reset value is already scale 1, the mode required for 168MHz --
  // set it explicitly anyway so the requirement is visible here.
  RCC->APB1ENR |= RCC_APB1ENR_PWREN; // PWR_CR is inaccessible until this is set
  PWR->CR |= PWR_CR_VOS;

  RCC->CR |= RCC_CR_HSEON;
  while (!(RCC->CR & RCC_CR_HSERDY)) {}

  // PLLCFGR must be written while the PLL is off (RM0090 7.3.2) -- source,
  // dividers, and multiplier all live here, not in CFGR, on this family.
  RCC->PLLCFGR = (PLLM << RCC_PLLCFGR_PLLM_Pos)
               | (PLLN << RCC_PLLCFGR_PLLN_Pos)
               | (PLLP_DIV2 << RCC_PLLCFGR_PLLP_Pos)
               | RCC_PLLCFGR_PLLSRC_HSE
               | (PLLQ << RCC_PLLCFGR_PLLQ_Pos);

  RCC->CR |= RCC_CR_PLLON;
  while (!(RCC->CR & RCC_CR_PLLRDY)) {}

  // AHB prescaler stays at /1 (HCLK = 168MHz); only APB1/APB2 need dividing
  // down from HCLK to stay under their own max clocks: APB1 max 42MHz (/4),
  // APB2 max 84MHz (/2).
  RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2))
            | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}
}
