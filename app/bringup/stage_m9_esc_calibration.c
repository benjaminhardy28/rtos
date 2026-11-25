// Stage M9 -- ESC throttle endpoint calibration + retest, plain PWM.
//
// Context: stage_m8's plain-PWM test got the ESCs beeping in response to
// signal, but motors never spun even at 50% throttle (1500us). Beeping
// without spinning is the classic symptom of an ESC/FC throttle endpoint
// mismatch: this ESC was last configured by Betaflight, and BLHeli_S/
// SimonK-derived ESCs calibrate their own internal min/max pulse-width
// endpoints to whatever min/max the FC actually sends during a specific
// power-up calibration sequence -- if that calibration doesn't match our
// assumed 1000-2000us range, the ESC can detect valid signal (hence
// beeping) while still refusing to treat anything as a real, in-range
// throttle command.
//
// The fix is the standard recalibration procedure: present MAX throttle
// immediately at power-up (before the ESC finishes its own boot sequence),
// hold it, then drop to MIN -- the ESC's bootloader-level calibration mode
// stores whatever pulse widths it sees at each stage as its new endpoints.
// All 4 motors together, since that's how real calibration is normally
// done (one shared signal timing driving every ESC at once).
//
// PROPELLERS OFF. Battery required. This has a real chance of spinning
// motors if calibration succeeds -- clear the area.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m9_esc_calibration.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "usb_cdc.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include <stddef.h>
#include <stdint.h>

#define PWM_PSC 83u          // 84MHz / (83+1) = 1MHz tick -- 1 tick = 1us
#define PWM_PERIOD_US 20000u // 50Hz
#define PWM_ARR (PWM_PERIOD_US - 1u)

#define PWM_MAX_US 2000u
#define PWM_MIN_US 1000u
#define PWM_SPIN_US 1500u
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

static void set_all(volatile uint32_t *ccr1, volatile uint32_t *ccr2, volatile uint32_t *ccr3, volatile uint32_t *ccr4, uint32_t value)
{
    *ccr1 = value;
    *ccr2 = value;
    *ccr3 = value;
    *ccr4 = value;
}

static void pwm_task(void *arg)
{
    (void)arg;

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);

    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_0, LL_GPIO_MODE_ALTERNATE); // Motor 1
    LL_GPIO_SetPinMode(GPIOB, LL_GPIO_PIN_1, LL_GPIO_MODE_ALTERNATE); // Motor 2
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_3, LL_GPIO_MODE_ALTERNATE); // Motor 3
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_2, LL_GPIO_MODE_ALTERNATE); // Motor 4
    LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_0, LL_GPIO_AF_2);
    LL_GPIO_SetAFPin_0_7(GPIOB, LL_GPIO_PIN_1, LL_GPIO_AF_2);
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_3, LL_GPIO_AF_1);
    LL_GPIO_SetAFPin_0_7(GPIOA, LL_GPIO_PIN_2, LL_GPIO_AF_1);
    LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_0, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOB, LL_GPIO_PIN_1, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_3, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_2, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    uint32_t ccmr2_ch3 = (PWM_MODE1 << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;
    uint32_t ccmr2_ch4 = (PWM_MODE1 << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;

    TIM3->PSC = PWM_PSC;
    TIM3->ARR = PWM_ARR;
    TIM3->CCMR2 = ccmr2_ch3 | ccmr2_ch4;
    TIM3->CCR3 = PWM_MAX_US; // set MAX before CEN so the very first period is already MAX
    TIM3->CCR4 = PWM_MAX_US;
    TIM3->CCER = TIM_CCER_CC3E | TIM_CCER_CC4E;

    TIM2->PSC = PWM_PSC;
    TIM2->ARR = PWM_ARR;
    TIM2->CCMR2 = ccmr2_ch3 | ccmr2_ch4;
    TIM2->CCR3 = PWM_MAX_US;
    TIM2->CCR4 = PWM_MAX_US;
    TIM2->CCER = TIM_CCER_CC3E | TIM_CCER_CC4E;

    TIM3->CR1 = TIM_CR1_ARPE;
    TIM2->CR1 = TIM_CR1_ARPE;
    TIM3->EGR = TIM_EGR_UG;
    TIM2->EGR = TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_CEN;
    TIM2->CR1 |= TIM_CR1_CEN;

    print("ESC calibration sequence starting. PROPS OFF, clear the area.\r\n");
    print("Holding MAX (2000us) on all 4 motors for 30s -- connect the battery ANY TIME during this window, no rush.\r\n");
    for (uint32_t elapsed = 0u; elapsed < 30000u; elapsed += 5000u) {
        os_delay_ticks(os_ticks_from_ms(5000u));
        print("... still holding MAX, connect battery now if you haven't\r\n");
    }

    print(">>> dropping to MIN (1000us) on all 4 motors for 10s -- listen for a calibration confirmation tone\r\n");
    set_all(&TIM3->CCR3, &TIM3->CCR4, &TIM2->CCR3, &TIM2->CCR4, PWM_MIN_US);
    os_delay_ticks(os_ticks_from_ms(10000u));

    print(">>> calibration sequence done. Holding MIN (disarmed) for 2s...\r\n");
    os_delay_ticks(os_ticks_from_ms(2000u));

    print(">>> raising ALL 4 motors to 1500us (50%) for 4s -- WATCH/TOUCH NOW\r\n");
    set_all(&TIM3->CCR3, &TIM3->CCR4, &TIM2->CCR3, &TIM2->CCR4, PWM_SPIN_US);
    os_delay_ticks(os_ticks_from_ms(4000u));

    print("back to MIN. test complete.\r\n");
    set_all(&TIM3->CCR3, &TIM3->CCR4, &TIM2->CCR3, &TIM2->CCR4, PWM_MIN_US);

    for (;;) {
        os_delay_ticks(os_ticks_from_ms(1000u));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_LOW, pwm_task, NULL, 256, "pwm");
}
