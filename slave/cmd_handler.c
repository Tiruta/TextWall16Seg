#include "cmd_handler.h"
#include "display_manager.h"
#include "scroll_engine.h"
#include "crc8.h"
#include "protocol.h"

#include "pico/stdlib.h"
#include "hardware/uart.h"
#include "hardware/irq.h"

#include <string.h>
#include <stdio.h>

/* ---- Receive ring buffer (filled by UART IRQ) ------------------------ */

static volatile uint8_t s_rx_buf[CMD_RX_BUF_SIZE];
static volatile uint8_t s_rx_head = 0;
static volatile uint8_t s_rx_tail = 0;

static void uart_rx_irq_handler(void) {
    while (uart_is_readable(SLAVE_UART_INST)) {
        uint8_t byte = (uint8_t)uart_getc(SLAVE_UART_INST);
        uint8_t next_head = (uint8_t)((s_rx_head + 1u) % CMD_RX_BUF_SIZE);
        if (next_head != s_rx_tail) {  /* drop byte if buffer full */
            s_rx_buf[s_rx_head] = byte;
            s_rx_head = next_head;
        }
    }
}

static int rx_getc(void) {
    if (s_rx_head == s_rx_tail) return -1;
    uint8_t byte = s_rx_buf[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1u) % CMD_RX_BUF_SIZE);
    return (int)byte;
}

/* ---- ACK/NAK sender ------------------------------------------------- */

static void send_ack(uint8_t cmd_echo, proto_status_t status) {
    uint8_t body[2] = { cmd_echo, (uint8_t)status };
    uint8_t crc     = crc8_maxim(body, 2);
    uart_putc_raw(SLAVE_UART_INST, (char)PROTO_ACK);
    uart_putc_raw(SLAVE_UART_INST, (char)cmd_echo);
    uart_putc_raw(SLAVE_UART_INST, (char)status);
    uart_putc_raw(SLAVE_UART_INST, (char)crc);
}

/* ---- Packet parser state machine ------------------------------------ */

typedef enum {
    PS_WAIT_SOF,
    PS_WAIT_CMD,
    PS_WAIT_LEN,
    PS_WAIT_PAYLOAD,
    PS_WAIT_CRC,
} parse_state_t;

static parse_state_t s_state = PS_WAIT_SOF;
static uint8_t       s_cmd;
static uint8_t       s_len;
static uint8_t       s_payload[PROTO_MAX_PAYLOAD];
static uint8_t       s_payload_idx;

/* CRC is computed over [CMD, LEN, PAYLOAD...] */
static uint8_t s_crc_buf[2 + PROTO_MAX_PAYLOAD];
static uint8_t s_crc_len;

/* ---- Command dispatcher ---------------------------------------------- */

/*
 * Convert absolute row index (as sent in payload) to local row index.
 * Returns 0xFF if the row is not owned by this slave.
 */
static uint8_t abs_to_local_row(uint8_t abs_row) {
    if (abs_row == 0xFF) return 0xFF;  /* broadcast sentinel handled per-command */
    if (abs_row < SLAVE_ROW_START) return 0xFF;
    uint8_t local = (uint8_t)(abs_row - SLAVE_ROW_START);
    if (local >= SLAVE_ROW_COUNT) return 0xFF;
    return local;
}

static void dispatch(uint8_t cmd, const uint8_t *payload, uint8_t len) {
    switch (cmd) {

    case CMD_SET_TEXT: {
        if (len < 2) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row = payload[0];
        uint8_t offset  = payload[1];
        uint8_t text_len = (uint8_t)(len - 2u);

        if (abs_row == 0xFF) {
            /* Broadcast: write to all rows on this slave */
            for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++) {
                display_manager_set_text(r, offset, (const char *)&payload[2], text_len);
            }
        } else {
            uint8_t lr = abs_to_local_row(abs_row);
            if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; } /* not our row */
            display_manager_set_text(lr, offset, (const char *)&payload[2], text_len);
        }
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_SET_SCROLL: {
        if (len < 4) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row  = payload[0];
        uint8_t dir_byte = payload[1];
        uint16_t step_ms = (uint16_t)(((uint16_t)payload[2] << 8) | payload[3]);
        uint8_t text_len = (uint8_t)(len - 4u);
        scroll_dir_t dir = (dir_byte == 0) ? SCROLL_DIR_LEFT : SCROLL_DIR_RIGHT;

        if (abs_row == 0xFF) {
            for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++) {
                scroll_engine_start(r, dir, step_ms,
                                    (const char *)&payload[4], text_len);
                display_manager_set_mode(r, (dir == SCROLL_DIR_LEFT)
                                              ? DISPLAY_MODE_SCROLL_LEFT
                                              : DISPLAY_MODE_SCROLL_RIGHT);
            }
        } else {
            uint8_t lr = abs_to_local_row(abs_row);
            if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; }
            scroll_engine_start(lr, dir, step_ms,
                                (const char *)&payload[4], text_len);
            display_manager_set_mode(lr, (dir == SCROLL_DIR_LEFT)
                                          ? DISPLAY_MODE_SCROLL_LEFT
                                          : DISPLAY_MODE_SCROLL_RIGHT);
        }
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_CLEAR: {
        if (len < 1) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row = payload[0];
        if (abs_row == 0xFF) {
            display_manager_clear_all();
            for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++) scroll_engine_stop(r);
        } else {
            uint8_t lr = abs_to_local_row(abs_row);
            if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; }
            scroll_engine_stop(lr);
            display_manager_clear_row(lr);
        }
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_SET_BRIGHTNESS: {
        if (len < 2) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row = payload[0];
        uint8_t level   = payload[1] & 0x0Fu;
        if (abs_row == 0xFF) {
            for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++)
                display_manager_set_brightness(r, level);
        } else {
            uint8_t lr = abs_to_local_row(abs_row);
            if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; }
            display_manager_set_brightness(lr, level);
        }
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_RAW_SEGMENTS: {
        /* Payload: [row][digit_start][count][ic1_0,ic2_0, ic1_1,ic2_1, ...] */
        if (len < 3) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row     = payload[0];
        uint8_t digit_start = payload[1];
        uint8_t count       = payload[2];
        if (len < (uint8_t)(3u + count * 2u)) {
            send_ack(cmd, STATUS_NAK_BAD_PARAM); return;
        }

        /* Split interleaved ic1/ic2 pairs */
        uint8_t ic1[SLAVE_DIGITS_PER_ROW], ic2[SLAVE_DIGITS_PER_ROW];
        uint8_t n = (count < SLAVE_DIGITS_PER_ROW) ? count : SLAVE_DIGITS_PER_ROW;
        for (uint8_t i = 0; i < n; i++) {
            ic1[i] = payload[3u + i * 2u];
            ic2[i] = payload[3u + i * 2u + 1u];
        }

        uint8_t lr = abs_to_local_row(abs_row);
        if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; }
        display_manager_set_raw(lr, digit_start, n, ic1, ic2);
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_SET_MODE: {
        if (len < 2) { send_ack(cmd, STATUS_NAK_BAD_PARAM); return; }
        uint8_t abs_row = payload[0];
        display_mode_t mode = (display_mode_t)payload[1];

        if (abs_row == 0xFF) {
            for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++) {
                display_manager_set_mode(r, mode);
                if (mode == DISPLAY_MODE_STATIC) scroll_engine_stop(r);
            }
        } else {
            uint8_t lr = abs_to_local_row(abs_row);
            if (lr == 0xFF) { send_ack(cmd, STATUS_ACK); return; }
            display_manager_set_mode(lr, mode);
            if (mode == DISPLAY_MODE_STATIC) scroll_engine_stop(lr);
        }
        send_ack(cmd, STATUS_ACK);
        break;
    }

    case CMD_PING:
        send_ack(CMD_PING, STATUS_ACK);
        break;

    case CMD_GET_STATUS:
        send_ack(CMD_GET_STATUS, STATUS_ACK);
        break;

    case CMD_RESET:
        display_manager_clear_all();
        for (uint8_t r = 0; r < SLAVE_ROW_COUNT; r++) scroll_engine_stop(r);
        send_ack(CMD_RESET, STATUS_ACK);
        break;

    default:
        send_ack(cmd, STATUS_NAK_UNKNOWN_CMD);
        break;
    }
}

/* ---- Packet parser feeder ------------------------------------------- */

static void parser_feed(uint8_t byte) {
    switch (s_state) {
    case PS_WAIT_SOF:
        if (byte == PROTO_SOF) {
            s_crc_len = 0;
            s_state = PS_WAIT_CMD;
        }
        break;
    case PS_WAIT_CMD:
        s_cmd = byte;
        s_crc_buf[s_crc_len++] = byte;
        s_state = PS_WAIT_LEN;
        break;
    case PS_WAIT_LEN:
        s_len = byte;
        s_crc_buf[s_crc_len++] = byte;
        s_payload_idx = 0;
        s_state = (byte > 0) ? PS_WAIT_PAYLOAD : PS_WAIT_CRC;
        break;
    case PS_WAIT_PAYLOAD:
        s_payload[s_payload_idx++] = byte;
        s_crc_buf[s_crc_len++] = byte;
        if (s_payload_idx >= s_len) s_state = PS_WAIT_CRC;
        break;
    case PS_WAIT_CRC: {
        uint8_t expected = crc8_maxim(s_crc_buf, s_crc_len);
        if (byte == expected) {
            dispatch(s_cmd, s_payload, s_len);
        } else {
            send_ack(s_cmd, STATUS_NAK_CRC);
        }
        s_state = PS_WAIT_SOF;
        break;
    }
    }
}

/* ---- Public API ------------------------------------------------------ */

void cmd_handler_init(void) {
    uart_init(SLAVE_UART_INST, SLAVE_UART_BAUD_RATE);
    gpio_set_function(SLAVE_UART_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(SLAVE_UART_RX_PIN, GPIO_FUNC_UART);

    /* Enable UART RX interrupt */
    int uart_irq = (SLAVE_UART_INST == uart0) ? UART0_IRQ : UART1_IRQ;
    irq_set_exclusive_handler(uart_irq, uart_rx_irq_handler);
    irq_set_enabled(uart_irq, true);
    uart_set_irq_enables(SLAVE_UART_INST, true, false);  /* RX irq only */

    s_state = PS_WAIT_SOF;
}

void cmd_handler_poll(void) {
    int byte;
    while ((byte = rx_getc()) >= 0) {
        parser_feed((uint8_t)byte);
    }
}
