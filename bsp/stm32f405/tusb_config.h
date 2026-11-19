// TinyUSB board config for bsp/stm32f405. Device mode only, one CDC
// (virtual serial port) interface, polled from a task via tud_task() --
// see usb_cdc.c. OPT_MCU_STM32F4/OPT_OS_NONE/OPT_MODE_* are plain integer
// macros defined earlier in tusb_option.h itself (before this file is
// included), not pulled from tusb_mcu.h -- confirmed against the vendored
// source, not assumed.
#pragma once

#define CFG_TUSB_MCU        OPT_MCU_STM32F4
#define CFG_TUSB_OS         OPT_OS_NONE // we drive tud_task() ourselves from a task, no OSAL locking needed

#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED) // OTG_FS is full-speed only on F405

#define CFG_TUSB_MEM_SECTION
#define CFG_TUSB_MEM_ALIGN __attribute__((aligned(4)))

#define CFG_TUD_ENDPOINT0_SIZE 64u

#define CFG_TUD_CDC 1u
#define CFG_TUD_CDC_RX_BUFSIZE 256u
#define CFG_TUD_CDC_TX_BUFSIZE 256u
#define CFG_TUD_CDC_EP_BUFSIZE 64u
