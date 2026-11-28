#include "rate_timer.h"
#include "../../include/os/semaphore.h"

// Hand-rolled register access, same policy as imu.c/spi.c in this BSP:
// addresses checked against ST's cmsis_device_f4 stm32f411xe.h.
#define RCC_APB1ENR        (*(volatile uint32_t *)0x40023840u)
#define RCC_APB1ENR_TIM2EN (1u << 0)

typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
} tim_regs_t;

#define TIM2 ((tim_regs_t *)0x40000000u)

#define TIM_CR1_CEN  (1u << 0)
#define TIM_DIER_UIE (1u << 0)
#define TIM_EGR_UG   (1u << 0)

#define NVIC_ISER0       (*(volatile uint32_t *)0xE000E100u) // covers IRQ0-31
#define TIM2_IRQ_BIT     (1u << 28)                           // TIM2_IRQn == 28

// TIM2 sits on APB1: PCLK1 is 50MHz with a /2 prescaler, so the timer
// kernel clock is x2 = 100MHz (== OS_CPU_HZ on this board).
#define RATE_TIMER_CLK_HZ 100000000u

static os_sem_t g_rate_tick;

void TIM2_IRQHandler(void)
{
    TIM2->SR = 0u; // rc_w0: writing 0 clears UIF (the only flag we enable)
    os_sem_give(&g_rate_tick);
}

void rate_timer_init(uint32_t period_us, uint32_t first_delay_us)
{
    if (first_delay_us == 0u || first_delay_us > period_us) {
        first_delay_us = period_us;
    }

    os_sem_init(&g_rate_tick, 0);

    RCC_APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->CR1 = 0u;
    TIM2->PSC = (RATE_TIMER_CLK_HZ / 1000000u) - 1u; // 1MHz counter: 1 count == 1us
    TIM2->ARR = period_us - 1u;
    TIM2->EGR = TIM_EGR_UG; // latch PSC/ARR now (they're preloaded otherwise)
    TIM2->SR = 0u;          // UG also sets UIF; clear so the first wait is a real period
    // Counter preload: update fires after (period - CNT) counts, so this
    // puts the first interrupt at first_delay_us and every subsequent one
    // at period_us intervals from there.
    TIM2->CNT = period_us - first_delay_us;
    TIM2->DIER = TIM_DIER_UIE;

    NVIC_ISER0 |= TIM2_IRQ_BIT;

    TIM2->CR1 = TIM_CR1_CEN;
}

void rate_timer_wait(void)
{
    os_sem_take(&g_rate_tick);
}
