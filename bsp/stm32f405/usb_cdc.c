// OTG_FS bring-up + tinyusb device glue. See usb_cdc.h.
//
// PA11/PA12 (D-/D+) are the only pins this needs -- deliberately not wiring
// the dedicated hardware VBUS-sense pin, since on this chip that's PA9,
// which bsp/stm32f405/uart.c already uses for USART1_TX. USB_OTG_GCCFG's
// NOVBUSSENS bit (confirmed against the real vendored stm32f405xx.h, not
// assumed) tells the OTG_FS core to skip hardware VBUS sensing and just
// assume power is present -- fine here since the board is only ever used
// bus-powered over this same cable anyway.
#include "usb_cdc.h"
#include "tusb.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"

void usb_cdc_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    RCC->AHB2ENR |= RCC_AHB2ENR_OTGFSEN;

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_11, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_12, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_11, LL_GPIO_AF_10);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_12, LL_GPIO_AF_10);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_11, LL_GPIO_SPEED_FREQ_VERY_HIGH);
    LL_GPIO_SetPinSpeed(GPIOA, LL_GPIO_PIN_12, LL_GPIO_SPEED_FREQ_VERY_HIGH);

    USB_OTG_FS->GCCFG |= USB_OTG_GCCFG_NOVBUSSENS;

    // tud_init() -> dcd_init() enables OTG_FS_IRQn itself (dwc2_dcd_int_enable
    // in the vendored dwc2_stm32.h) at the NVIC reset-default priority, same
    // as every other peripheral ISR in this RTOS (EXTI1/EXTI4/USART1/
    // DMA2_Stream2) -- none of them call NVIC_SetPriority either.
    tud_init(0);
}

void usb_cdc_task(void)
{
    tud_task();
}

void usb_cdc_write(const uint8_t *data, uint32_t len)
{
    if (!tud_cdc_connected()) {
        return;
    }
    tud_cdc_write(data, len);
    tud_cdc_write_flush();
}

void OTG_FS_IRQHandler(void)
{
    tud_int_handler(0);
}
