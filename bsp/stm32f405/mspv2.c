#include "mspv2.h"
#include <stddef.h>

#define MAX_PAYLOAD 32u // larger than either message we handle (5 and 9 bytes)

typedef enum {
    STATE_WAIT_DOLLAR,
    STATE_WAIT_X,
    STATE_WAIT_DIR,
    STATE_FLAG,
    STATE_FUNC_LO,
    STATE_FUNC_HI,
    STATE_SIZE_LO,
    STATE_SIZE_HI,
    STATE_PAYLOAD,
    STATE_CRC,
} mspv2_state_t;

static mspv2_state_t g_state = STATE_WAIT_DOLLAR;
static uint16_t g_function;
static uint16_t g_size;
static uint8_t g_payload[MAX_PAYLOAD];
static uint16_t g_payload_idx;
static uint8_t g_crc;

// Diagnostics -- same funnel shape as micolink.c's.
volatile uint32_t g_mspv2_sync_count;
volatile uint32_t g_mspv2_reached_crc_count;
volatile uint32_t g_mspv2_crc_ok_count;
volatile uint16_t g_mspv2_last_function;

// CRC8-DVB-S2, poly 0xD5, as used by INAV's crc8_dvb_s2() (src/main/common/crc.c).
static uint8_t crc8_dvb_s2(uint8_t crc, uint8_t byte)
{
    uint8_t i;

    crc ^= byte;
    for (i = 0; i < 8u; i++) {
        crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0xD5u) : (uint8_t)(crc << 1);
    }
    return crc;
}

// mspSensorRangefinderDataMessage_t: quality(u8) + distanceMm(i32 LE)
static void parse_rangefinder(const uint8_t *p, mspv2_sensor_data_t *out)
{
    out->quality = p[0];
    out->distance_mm = (int32_t)((uint32_t)p[1] | ((uint32_t)p[2] << 8) | ((uint32_t)p[3] << 16) | ((uint32_t)p[4] << 24));
}

// mspSensorOpflowDataMessage_t: quality(u8) + motionX(i32 LE) + motionY(i32 LE)
static void parse_optic_flow(const uint8_t *p, mspv2_sensor_data_t *out)
{
    out->quality = p[0];
    out->motion_x = (int32_t)((uint32_t)p[1] | ((uint32_t)p[2] << 8) | ((uint32_t)p[3] << 16) | ((uint32_t)p[4] << 24));
    out->motion_y = (int32_t)((uint32_t)p[5] | ((uint32_t)p[6] << 8) | ((uint32_t)p[7] << 16) | ((uint32_t)p[8] << 24));
}

mspv2_sensor_kind_t mspv2_feed_byte(uint8_t byte, mspv2_sensor_data_t *out)
{
    switch (g_state) {
    case STATE_WAIT_DOLLAR:
        if (byte == '$') {
            g_state = STATE_WAIT_X;
            g_mspv2_sync_count++;
        }
        return MSPV2_SENSOR_NONE;

    case STATE_WAIT_X:
        g_state = (byte == 'X') ? STATE_WAIT_DIR : STATE_WAIT_DOLLAR;
        return MSPV2_SENSOR_NONE;

    case STATE_WAIT_DIR:
        g_state = STATE_FLAG; // accept either '<' or '>'
        return MSPV2_SENSOR_NONE;

    case STATE_FLAG:
        g_crc = crc8_dvb_s2(0u, byte); // CRC starts here -- flag is the first byte it covers, not $/X/dir
        g_state = STATE_FUNC_LO;
        return MSPV2_SENSOR_NONE;

    case STATE_FUNC_LO:
        g_crc = crc8_dvb_s2(g_crc, byte);
        g_function = byte;
        g_state = STATE_FUNC_HI;
        return MSPV2_SENSOR_NONE;

    case STATE_FUNC_HI:
        g_crc = crc8_dvb_s2(g_crc, byte);
        g_function |= (uint16_t)byte << 8;
        g_mspv2_last_function = g_function;
        g_state = STATE_SIZE_LO;
        return MSPV2_SENSOR_NONE;

    case STATE_SIZE_LO:
        g_crc = crc8_dvb_s2(g_crc, byte);
        g_size = byte;
        g_state = STATE_SIZE_HI;
        return MSPV2_SENSOR_NONE;

    case STATE_SIZE_HI:
        g_crc = crc8_dvb_s2(g_crc, byte);
        g_size |= (uint16_t)byte << 8;
        if (g_size > MAX_PAYLOAD) {
            g_state = STATE_WAIT_DOLLAR; // can't be one of our messages; resync
            return MSPV2_SENSOR_NONE;
        }
        g_payload_idx = 0;
        g_state = (g_size == 0u) ? STATE_CRC : STATE_PAYLOAD;
        return MSPV2_SENSOR_NONE;

    case STATE_PAYLOAD:
        g_crc = crc8_dvb_s2(g_crc, byte);
        g_payload[g_payload_idx++] = byte;
        if (g_payload_idx == g_size) {
            g_state = STATE_CRC;
        }
        return MSPV2_SENSOR_NONE;

    case STATE_CRC:
        g_state = STATE_WAIT_DOLLAR; // one frame attempt, pass or fail, always resets here
        g_mspv2_reached_crc_count++;
        if (byte != g_crc) {
            return MSPV2_SENSOR_NONE;
        }
        g_mspv2_crc_ok_count++;

        if (g_function == MSPV2_FUNC_RANGEFINDER && g_size >= 5u) {
            parse_rangefinder(g_payload, out);
            return MSPV2_SENSOR_RANGEFINDER;
        }
        if (g_function == MSPV2_FUNC_OPTIC_FLOW && g_size >= 9u) {
            parse_optic_flow(g_payload, out);
            return MSPV2_SENSOR_OPTIC_FLOW;
        }
        return MSPV2_SENSOR_NONE;

    default:
        g_state = STATE_WAIT_DOLLAR;
        return MSPV2_SENSOR_NONE;
    }
}
