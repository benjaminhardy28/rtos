// RCC (Reset and Clock Control) bring-up for real STM32F411 silicon: HSE 25MHz
// crystal -> PLL -> 100MHz SYSCLK, the chip's rated max. (Reset default is the
// 16MHz HSI, not HSE -- F4's HSI runs at 16MHz where F1's runs at 8MHz.)

#include "clock.h"

#define RCC_CR      (*(volatile uint32_t *)0x40023800u)
#define RCC_PLLCFGR (*(volatile uint32_t *)0x40023804u)
#define RCC_CFGR    (*(volatile uint32_t *)0x40023808u)
#define RCC_APB1ENR (*(volatile uint32_t *)0x40023840u)
#define PWR_CR      (*(volatile uint32_t *)0x40007000u)
#define FLASH_ACR   (*(volatile uint32_t *)0x40023C00u)

#define RCC_CR_HSEON  (1u << 16)
#define RCC_CR_HSERDY (1u << 17)
#define RCC_CR_PLLON  (1u << 24)
#define RCC_CR_PLLRDY (1u << 25)

#define RCC_APB1ENR_PWREN (1u << 28) // PWR_CR is inaccessible until this is set

#define PWR_CR_VOS_SCALE1 (3u << 14) // bits[15:14] (verified against ST's stm32f411xe.h) -- required above 84MHz; scale 2 is the reset default

// SYSCLK = ((HSE / PLLM) * PLLN) / PLLP = ((25MHz / 25) * 200) / 2 = 100MHz.
// PLLM=25 brings the VCO input to 1MHz (ST-recommended 1-2MHz for jitter).
#define RCC_PLLCFGR_PLLM_25    (25u << 0)
#define RCC_PLLCFGR_PLLN_200   (200u << 6)
#define RCC_PLLCFGR_PLLP_DIV2  (0u << 16)  // field encodes (PLLP/2 - 1); 0 == /2
#define RCC_PLLCFGR_PLLSRC_HSE (1u << 22)
#define RCC_PLLCFGR_PLLQ_4     (4u << 24)  // unused (no USB OTG FS clock derived here) -- just a legal value

#define RCC_CFGR_PRESC_MASK  (0xFFFu << 4) // HPRE[7:4] + PPRE1[12:10] + PPRE2[15:13]
#define RCC_CFGR_PPRE1_DIV2  (4u << 10) // APB1 max is 50MHz, so /2 from 100MHz HCLK
#define RCC_CFGR_PPRE2_DIV1  (0u << 13) // APB2 max is 100MHz, same as HCLK -- no division needed
#define RCC_CFGR_SW_PLL      (2u << 0)
#define RCC_CFGR_SWS_MASK    (3u << 2)
#define RCC_CFGR_SWS_PLL     (2u << 2)

#define FLASH_ACR_LATENCY_3WS (3u << 0) // required for >90MHz reads at 2.7-3.6V (RM0383 Table 5)
#define FLASH_ACR_PRFTEN      (1u << 8)
#define FLASH_ACR_ICEN        (1u << 9)  // instruction cache
#define FLASH_ACR_DCEN        (1u << 10) // data cache

void clock_init(void)
{
  // Flash must be able to keep up with 100MHz fetches before we switch SYSCLK to the PLL 
  FLASH_ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_LATENCY_3WS;


  RCC_APB1ENR |= RCC_APB1ENR_PWREN;
  PWR_CR |= PWR_CR_VOS_SCALE1;

  RCC_CR |= RCC_CR_HSEON;
  while (!(RCC_CR & RCC_CR_HSERDY)) {}

  // PLLCFGR must be written while the PLL is off (RM0383 6.3.2) -- source,
  // dividers, and multiplier all live here, not in CFGR, on this family.
  RCC_PLLCFGR = RCC_PLLCFGR_PLLM_25
              | RCC_PLLCFGR_PLLN_200
              | RCC_PLLCFGR_PLLP_DIV2
              | RCC_PLLCFGR_PLLSRC_HSE
              | RCC_PLLCFGR_PLLQ_4;

  RCC_CR |= RCC_CR_PLLON;
  while (!(RCC_CR & RCC_CR_PLLRDY)) {}

  // AHB prescaler stays at /1 (HCLK = 100MHz); only APB1/APB2 need dividing
  // down from HCLK to stay under their own max clocks.
  RCC_CFGR = (RCC_CFGR & ~RCC_CFGR_PRESC_MASK) | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1;

  RCC_CFGR = (RCC_CFGR & ~0x3u) | RCC_CFGR_SW_PLL;
  while ((RCC_CFGR & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL) {}
}
