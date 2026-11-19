// USB descriptors for the stm32f405 debug CDC port -- the three callbacks
// here (device/configuration/string) are the ones tinyusb's usbd.c core
// requires the application to provide; everything else (BOS, device
// qualifier, other-speed config) has a weak default in usbd.c that's fine
// to leave alone for a full-speed-only, non-composite-beyond-CDC device.
//
// VID/PID use pid.codes' 0xCAFE test VID, the long-established convention
// for hobby/non-commercial TinyUSB devices that don't own a real USB-IF
// VID -- see https://pid.codes/1209/ -- not meant for commercial
// distribution, which is not what this board is for.
#include "tusb.h"
#include <string.h>

#define USB_VID 0xCafeu
#define USB_PID 0x4005u // arbitrary, distinct from TinyUSB's own example PIDs

#define USB_BCD 0x0200u // USB 2.0

enum {
    ITF_NUM_CDC = 0,
    ITF_NUM_CDC_DATA,
    ITF_NUM_TOTAL,
};

#define EPNUM_CDC_NOTIF 0x82u
#define EPNUM_CDC_OUT   0x01u
#define EPNUM_CDC_IN    0x81u

static const tusb_desc_device_t device_descriptor = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = USB_BCD,

    // Composite-device class codes (0xEF/0x02/0x01) are required here
    // specifically because CDC's control+data pair needs an Interface
    // Association Descriptor to be recognized correctly by the host --
    // a plain CDC class code at the device level only works for
    // single-interface devices, which this isn't.
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,

    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = 0x0100u,

    .iManufacturer = 0x01u,
    .iProduct = 0x02u,
    .iSerialNumber = 0x03u,

    .bNumConfigurations = 0x01u,
};

uint8_t const *tud_descriptor_device_cb(void)
{
    return (uint8_t const *)&device_descriptor;
}

#define CONFIG_TOTAL_LEN (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN)

static const uint8_t configuration_descriptor[] = {
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00u, 100u),
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 4, EPNUM_CDC_NOTIF, 8, EPNUM_CDC_OUT, EPNUM_CDC_IN, CFG_TUD_CDC_EP_BUFSIZE),
};

uint8_t const *tud_descriptor_configuration_cb(uint8_t index)
{
    (void)index;
    return configuration_descriptor;
}

static const char *const string_table[] = {
    (const char[]){0x09, 0x04},     // 0: supported language = English (0x0409)
    "rtos",                         // 1: manufacturer
    "stm32f405 debug CDC",         // 2: product
    "0001",                        // 3: serial
    "rtos debug port",             // 4: CDC interface name
};

static uint16_t string_desc_buf[32];

uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid)
{
    uint8_t chr_count;

    (void)langid;

    if (index == 0u) {
        string_desc_buf[1] = (uint16_t)(string_table[0][0] | ((uint16_t)string_table[0][1] << 8));
        chr_count = 1u;
    } else {
        const char *str;
        uint32_t i;

        if (index >= (sizeof(string_table) / sizeof(string_table[0]))) {
            return NULL;
        }
        str = string_table[index];
        chr_count = (uint8_t)strlen(str);
        if (chr_count > 31u) {
            chr_count = 31u;
        }
        for (i = 0; i < chr_count; i++) {
            string_desc_buf[1 + i] = (uint16_t)str[i];
        }
    }

    string_desc_buf[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (2u * chr_count + 2u));

    return string_desc_buf;
}
