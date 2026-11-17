// MSPv2 parser for the two MicoAir MTF-02P sensor messages. This is what
// the module actually transmits (confirmed by capturing and decoding the
// raw byte stream -- NOT Micolink, despite the jumper being in the position
// documentation suggested was Micolink/default, and NOT MSPv1 either: the
// captured frames' CRC8-DVB-S2 checksums match MSPv2 framing exactly across
// multiple independent samples). Frame format, CRC8 algorithm, and the two
// payload structs are all standard INAV MSP messages, not MicoAir-specific,
// verified against:
// https://github.com/iNavFlight/inav/blob/master/src/main/msp/msp_protocol_v2_sensor_msg.h
// https://github.com/iNavFlight/inav/blob/master/src/main/common/crc.c
#pragma once
#include <stdint.h>

#define MSPV2_FUNC_RANGEFINDER 0x1F01u
#define MSPV2_FUNC_OPTIC_FLOW  0x1F02u

// Diagnostics -- same funnel shape as micolink.c's (see mspv2.c for details).
extern volatile uint32_t g_mspv2_sync_count;
extern volatile uint32_t g_mspv2_reached_crc_count;
extern volatile uint32_t g_mspv2_crc_ok_count;
extern volatile uint16_t g_mspv2_last_function;

typedef enum {
    MSPV2_SENSOR_NONE = 0, // mspv2_feed_byte() hasn't completed a recognized frame
    MSPV2_SENSOR_RANGEFINDER,
    MSPV2_SENSOR_OPTIC_FLOW,
} mspv2_sensor_kind_t;

typedef struct {
    uint8_t quality;      // [0,255], both message types
    int32_t distance_mm;  // MSPV2_SENSOR_RANGEFINDER only; negative = out of range
    int32_t motion_x;     // MSPV2_SENSOR_OPTIC_FLOW only
    int32_t motion_y;     // MSPV2_SENSOR_OPTIC_FLOW only
} mspv2_sensor_data_t;

// Feed one received byte at a time (e.g. from uart_read_byte()). Returns
// which sensor message just finished parsing (filling *out accordingly),
// or MSPV2_SENSOR_NONE otherwise (still mid-frame, a CRC failure, or some
// other function code we don't handle).
mspv2_sensor_kind_t mspv2_feed_byte(uint8_t byte, mspv2_sensor_data_t *out);
