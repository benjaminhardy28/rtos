#include <stdint.h>

typedef void (*isr_t)(void);

extern uint32_t _estack;

extern uint32_t __data_load__;
extern uint32_t __data_start__;
extern uint32_t __data_end__;
extern uint32_t __bss_start__;
extern uint32_t __bss_end__;

void os_boot_main(void);

void Reset_Handler(void);
void Default_Handler(void);

// weak alias tells linker to use Default_Handler if no other definition is found
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

// Weak (unlike EXTI1_IRQHandler/USART1_IRQHandler below, which every board's
// BSP implements): bsp/stm32f411/spi.c and bsp/stm32f405/spi.c each define
// a real DMA2_Stream2_IRQHandler, backing their own spi1_transfer_dma() --
// same DMA2 Stream2 (SPI1_RX)/Stream3 (SPI1_TX)/Channel3 wiring on both,
// confirmed against RM0090's DMA2 request mapping table. Other boards
// never enable this IRQ in NVIC, so falling back to Default_Handler here
// is harmless -- it just keeps this shared startup.c linking for them.
void DMA2_Stream2_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

// Weak for the same reason as DMA2_Stream2_IRQHandler above: only
// bsp/stm32f405/imu.c defines a real EXTI4_IRQHandler, for the ICM42688P's
// INT1 data-ready pulse on PC4/EXTI4. Other boards' IMUs use EXTI1 instead
// (see EXTI1_IRQHandler below) and never enable EXTI4 in NVIC.
void EXTI4_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

// Weak for the same reason: only bsp/stm32f411/imu.c defines a real
// EXTI1_IRQHandler, for the BMI270's INT1 data-ready pulse on PA1/EXTI1.
// stm32f103 doesn't use interrupt-driven IMU wakeup at all, and stm32f405's
// gyro uses EXTI4 instead (see EXTI4_IRQHandler above) -- neither enables
// EXTI1 in NVIC, so falling back to Default_Handler here is harmless.
void EXTI1_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

// USART1_IRQHandler is a real (non-weak) handler defined in bsp/stm32f103/uart.c
// -- the first peripheral interrupt in this RTOS. Everything else (SPI, I2C)
// is polled synchronously within task context; USART1 needs an ISR because at
// 115200 baud bytes arrive every ~87us, far faster than the 1ms tick can poll.
void USART1_IRQHandler(void);

// Weak for the same reason as the others above: only bsp/stm32f405/usb_cdc.c
// defines a real OTG_FS_IRQHandler, for the debug CDC port's USB interrupt.
// Other boards never enable this IRQ.
void OTG_FS_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));

__attribute__((section(".isr_vector"))) // place vector table in special section for vector table, defined at address 0x0
const isr_t isr_vector[] = {
  (isr_t)&_estack,
  Reset_Handler,
  NMI_Handler,
  HardFault_Handler,
  MemManage_Handler,
  BusFault_Handler,
  UsageFault_Handler,
  0, 0, 0, 0,
  SVC_Handler,
  DebugMon_Handler,
  0,
  PendSV_Handler,
  SysTick_Handler,
  [16 ... 82] = Default_Handler, // IRQ0-66 -- unused, never enabled in NVIC (except EXTI1/EXTI4/USART1/DMA2_Stream2 below)
  [23] = EXTI1_IRQHandler,       // EXTI1_IRQn = 7 -> vector index 16+7
  [26] = EXTI4_IRQHandler,       // EXTI4_IRQn = 10 -> vector index 16+10
  [53] = USART1_IRQHandler,      // USART1_IRQn = 37 -> vector index 16+37
  [74] = DMA2_Stream2_IRQHandler, // DMA2_Stream2_IRQn = 58 -> vector index 16+58
  [83] = OTG_FS_IRQHandler,      // OTG_FS_IRQn = 67 -> vector index 16+67
};

static void os_copy_words(uint32_t *dst, const uint32_t *src, uint32_t *end)
{
  while (dst < end) {
    *dst++ = *src++;
  }
}

static void os_zero_words(uint32_t *dst, uint32_t *end)
{
  while (dst < end) {
    *dst++ = 0;
  }
}

// Initialize memory
void Reset_Handler(void)
{   // execution pauses here when a debugger halts at reset (e.g. Renode's `-S`-style start)
  os_copy_words(&__data_start__, &__data_load__, &__data_end__);

  os_zero_words(&__bss_start__, &__bss_end__);

  os_boot_main();

  while (1) {}
}

void Default_Handler(void)
{
  while (1) {}
}
