// Stage M8 -- plain legacy PWM fallback test, completely bypassing dshot.c.
//
// Context: the DSHOT implementation has now been cross-checked in detail
// against Betaflight's actual production driver (pin/AF mapping, CRC
// formula, bit ordering, idle-padding count/value, and duty-cycle ratios
// all verified to match), and the DMA-completion and idle-gap bugs found
// along the way are both fixed. Yet BEEP1 and real throttle commands still
// produce zero ESC response at both DSHOT600 and DSHOT150. Plain 50Hz PWM
// on Motor 1 alone (no CRC, no framing, no DMA) ALSO produced nothing,
// which strongly rules out our DSHOT code as the cause for that channel.
//
// This extends the same minimal PWM technique to all 4 motors, tested one
// at a time, to see whether the problem is isolated to a single channel
// (pointing at something physical/channel-specific, like the earlier
// solder-short repair having damaged just that trace) or affects all 4
// uniformly (pointing at something systemic -- ESC arming/power/config --
// rather than a single damaged signal path).
//
// PROPELLERS OFF. Battery required (ESC is battery-powered, not USB).
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m8_pwm_fallback_test.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "usb_cdc.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include <stddef.h>
#include <stdint.h>

#define PWM_PSC 83u          // (84MHz / (83+1)) = 1MHz tick -- 1 tick = 1us
#define PWM_PERIOD_US 20000u // 50Hz
#define PWM_ARR (PWM_PERIOD_US - 1u)

#define PWM_STOP_US 1000u // standard "disarmed/minimum" pulse width
#define PWM_SPIN_US 1500u // 50% into the 1000-2000us throttle range -- audio has proven unreliable, this is for feeling vibration/torque by touch instead
#define PWM_MODE1 6u

static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();

    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}

static void print(const char *s)
{
    uint32_t len = 0u;

    while (s[len] != '\0') {
        len++;
    }
    usb_cdc_write((const uint8_t *)s, len);
}

// Sets up one motor's pin/timer channel for standalone 50Hz PWM and holds
// STOP, then SPIN, then back to STOP -- fully self-contained per call so
// each motor is tested in isolation, one at a time. ccmr2_val is the full
// precomputed CCMR2 register value (mode + preload-enable bits for the
// specific channel in use) -- passed in rather than derived, since OC3PE
// (bit 3) and OC4PE (bit 11) aren't a simple shift away from OC3M_Pos/
// OC4M_Pos (bits 4 and 12).
static void test_motor_pwm(const char *label, GPIO_TypeDef *port, uint32_t pin, uint32_t af,
                            TIM_TypeDef *tim, volatile uint32_t *ccr, uint32_t ccmr2_val, uint32_t ccer_bit)
{
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_0_7(port, pin, af);
    LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    tim->PSC = PWM_PSC;
    tim->ARR = PWM_ARR;
    tim->CCMR2 = ccmr2_val;
    *ccr = PWM_STOP_US;
    tim->CCER = ccer_bit;
    tim->CR1 = TIM_CR1_ARPE;
    tim->EGR = TIM_EGR_UG;
    tim->CR1 |= TIM_CR1_CEN;

    print(">>> ");
    print(label);
    print(": holding STOP (1000us) for 3s to let the ESC arm. Get your finger ready to lightly touch this motor.\r\n");
    os_delay_ticks(os_ticks_from_ms(3000u));

    print(">>> ");
    print(label);
    print(": raising to SPIN (1500us) for 4s -- TOUCH THIS MOTOR LIGHTLY NOW, feel for any vibration/torque\r\n");
    *ccr = PWM_SPIN_US;
    os_delay_ticks(os_ticks_from_ms(4000u));

    print(label);
    print(": back to STOP, timer off\r\n\r\n");
    *ccr = PWM_STOP_US;
    os_delay_ticks(os_ticks_from_ms(1000u));
    tim->CR1 &= ~TIM_CR1_CEN;
    tim->CCER = 0u;
}

static void pwm_task(void *arg)
{
    (void)arg;

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

    print("Plain PWM fallback test, all 4 motors one at a time, no DSHOT/DMA/CRC at all.\r\n\r\n");

    uint32_t ccmr2_ch3 = (PWM_MODE1 << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;
    uint32_t ccmr2_ch4 = (PWM_MODE1 << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;

    test_motor_pwm("Motor 1 (PB0/TIM3_CH3)", GPIOB, LL_GPIO_PIN_0, LL_GPIO_AF_2, TIM3, &TIM3->CCR3, ccmr2_ch3, TIM_CCER_CC3E);
    test_motor_pwm("Motor 2 (PB1/TIM3_CH4)", GPIOB, LL_GPIO_PIN_1, LL_GPIO_AF_2, TIM3, &TIM3->CCR4, ccmr2_ch4, TIM_CCER_CC4E);
    test_motor_pwm("Motor 3 (PA3/TIM2_CH4)", GPIOA, LL_GPIO_PIN_3, LL_GPIO_AF_1, TIM2, &TIM2->CCR4, ccmr2_ch4, TIM_CCER_CC4E);
    test_motor_pwm("Motor 4 (PA2/TIM2_CH3)", GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_1, TIM2, &TIM2->CCR3, ccmr2_ch3, TIM_CCER_CC3E);

    print("all 4 motors tested via plain PWM. test complete.\r\n");
    for (;;) {
        os_delay_ticks(os_ticks_from_ms(1000u));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_LOW, pwm_task, NULL, 256, "pwm");
}
