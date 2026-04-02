#include "host_serial.h"
#include "crc8.h"
#include "pico/stdlib.h"
#include <stdio.h>
#include <string.h>

/* ---- Parser state ---------------------------------------------------- */

typedef enum {
    STATE_WAIT_SOF,
    STATE_WAIT_CMD,
    STATE_WAIT_MASK_HI,
    STATE_WAIT_MASK_LO,
    STATE_WAIT_LEN,
    STATE_WAIT_PAYLOAD,
    STATE_WAIT_CRC,
} parse_state_t;

static parse_state_t  s_state = STATE_WAIT_SOF;
static host_packet_t  s_pkt;
static uint8_t        s_payload_idx;
static host_packet_cb_t s_callback;

/* CRC covers [CMD, TARGET_MASK_HI, TARGET_MASK_LO, LEN, PAYLOAD...] */
static uint8_t s_crc_buf[4 + PROTO_MAX_PAYLOAD];
static uint8_t s_crc_buf_len;

/* ---- Private helpers ------------------------------------------------- */

static void parser_reset(void) {
    s_state       = STATE_WAIT_SOF;
    s_crc_buf_len = 0;
    s_payload_idx = 0;
}

static void parser_feed(uint8_t byte) {
    switch (s_state) {
        case STATE_WAIT_SOF:
            if (byte == PROTO_SOF) {
                memset(&s_pkt, 0, sizeof(s_pkt));
                s_crc_buf_len = 0;
                s_state = STATE_WAIT_CMD;
            }
            break;

        case STATE_WAIT_CMD:
            s_pkt.cmd = byte;
            s_crc_buf[s_crc_buf_len++] = byte;
            s_state = STATE_WAIT_MASK_HI;
            break;

        case STATE_WAIT_MASK_HI:
            s_pkt.target_mask = (uint16_t)((uint16_t)byte << 8);
            s_crc_buf[s_crc_buf_len++] = byte;
            s_state = STATE_WAIT_MASK_LO;
            break;

        case STATE_WAIT_MASK_LO:
            s_pkt.target_mask |= byte;
            s_crc_buf[s_crc_buf_len++] = byte;
            s_state = STATE_WAIT_LEN;
            break;

        case STATE_WAIT_LEN:
            s_pkt.len = byte;
            s_crc_buf[s_crc_buf_len++] = byte;
            s_payload_idx = 0;
            s_state = (byte > 0) ? STATE_WAIT_PAYLOAD : STATE_WAIT_CRC;
            break;

        case STATE_WAIT_PAYLOAD:
            s_pkt.payload[s_payload_idx++] = byte;
            s_crc_buf[s_crc_buf_len++] = byte;
            if (s_payload_idx >= s_pkt.len)
                s_state = STATE_WAIT_CRC;
            break;

        case STATE_WAIT_CRC: {
            uint8_t expected = crc8_maxim(s_crc_buf, s_crc_buf_len);
            if (byte == expected) {
                if (s_callback) s_callback(&s_pkt);
            }
            /* Reset regardless — a bad CRC just silently drops the packet */
            parser_reset();
            break;
        }
    }
}

/* ---- Public API ------------------------------------------------------ */

void host_serial_init(host_packet_cb_t callback) {
    s_callback = callback;
    parser_reset();
}

void host_serial_send_ack(uint8_t cmd_echo, proto_status_t status) {
    uint8_t body[2] = { cmd_echo, (uint8_t)status };
    uint8_t crc     = crc8_maxim(body, 2);
    putchar_raw(PROTO_ACK);
    putchar_raw(cmd_echo);
    putchar_raw((uint8_t)status);
    putchar_raw(crc);
}

void host_serial_poll(void) {
    /* getchar_timeout_us(0) returns PICO_ERROR_TIMEOUT if no byte available */
    int c;
    while ((c = getchar_timeout_us(0)) != PICO_ERROR_TIMEOUT) {
        parser_feed((uint8_t)c);
    }
}
