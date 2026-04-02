#include "slave_uart.h"
#include "uart_tx.pio.h"
#include "uart_rx.pio.h"
#include "crc8.h"

#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"

#include <string.h>

/* ---- Private state --------------------------------------------------- */

static slave_channel_t channels[SLAVE_MAX_CHANNELS];
static uint tx_program_offset_pio0;
static uint rx_program_offset_pio0;
static uint tx_program_offset_pio1;
static uint rx_program_offset_pio1;

/* Simple ACK parser state per slave */
typedef enum { ACK_WAIT_SOF, ACK_WAIT_CMD, ACK_WAIT_STATUS, ACK_WAIT_CRC } ack_parse_state_t;

typedef struct {
    ack_parse_state_t state;
    uint8_t cmd_echo;
    uint8_t status;
    bool    ready;
    proto_status_t result_status;
} ack_parser_t;

static ack_parser_t ack_parsers[SLAVE_MAX_CHANNELS];

/* ---- Helpers --------------------------------------------------------- */

static void ack_parser_reset(ack_parser_t *p) {
    p->state = ACK_WAIT_SOF;
    p->ready = false;
}

static void ack_parser_feed(ack_parser_t *p, uint8_t byte) {
    switch (p->state) {
        case ACK_WAIT_SOF:
            if (byte == PROTO_ACK) p->state = ACK_WAIT_CMD;
            break;
        case ACK_WAIT_CMD:
            p->cmd_echo = byte;
            p->state = ACK_WAIT_STATUS;
            break;
        case ACK_WAIT_STATUS:
            p->status = byte;
            p->state = ACK_WAIT_CRC;
            break;
        case ACK_WAIT_CRC: {
            uint8_t body[2] = { p->cmd_echo, p->status };
            uint8_t expected = crc8_maxim(body, 2);
            if (byte == expected) {
                p->result_status = (proto_status_t)p->status;
                p->ready = true;
            }
            p->state = ACK_WAIT_SOF;
            break;
        }
    }
}

/* ---- Public API ------------------------------------------------------ */

void slave_uart_init(void) {
    /* Load PIO programs once per block */
    tx_program_offset_pio0 = pio_add_program(pio0, &uart_tx_program);
    rx_program_offset_pio0 = pio_add_program(pio0, &uart_rx_program);

    /* pio1 used if we need more than 2 pairs from pio0 */
    tx_program_offset_pio1 = pio_add_program(pio1, &uart_tx_program);
    rx_program_offset_pio1 = pio_add_program(pio1, &uart_rx_program);

    for (uint8_t i = 0; i < SLAVE_MAX_CHANNELS; i++) {
        slave_channel_t *ch = &channels[i];
        memset(ch, 0, sizeof(*ch));
        ch->id      = i;
        ch->active  = true;
        ch->tx_pin  = SLAVE_TX_PIN_BASE + (uint)(i * 2);
        ch->rx_pin  = SLAVE_TX_PIN_BASE + (uint)(i * 2) + 1;

        /* First two slaves use pio0 SM 0/1 (TX) and 2/3 (RX);
           remaining slaves use pio1. */
        if (i < 2) {
            ch->pio_index = 0;
            ch->sm_tx     = (uint)(i * 2);       /* SM 0 or 2 */
            ch->sm_rx     = (uint)(i * 2) + 1;   /* SM 1 or 3 */
            uart_tx_program_init(pio0, ch->sm_tx, tx_program_offset_pio0,
                                 ch->tx_pin, SLAVE_UART_BAUD);
            uart_rx_program_init(pio0, ch->sm_rx, rx_program_offset_pio0,
                                 ch->rx_pin, SLAVE_UART_BAUD);
        } else {
            ch->pio_index = 1;
            ch->sm_tx     = (uint)((i - 2) * 2);
            ch->sm_rx     = (uint)((i - 2) * 2) + 1;
            uart_tx_program_init(pio1, ch->sm_tx, tx_program_offset_pio1,
                                 ch->tx_pin, SLAVE_UART_BAUD);
            uart_rx_program_init(pio1, ch->sm_rx, rx_program_offset_pio1,
                                 ch->rx_pin, SLAVE_UART_BAUD);
        }

        ack_parser_reset(&ack_parsers[i]);
    }
}

void slave_uart_send(uint8_t slave_id, const uint8_t *buf, uint8_t len) {
    if (slave_id >= SLAVE_MAX_CHANNELS) return;
    slave_channel_t *ch = &channels[slave_id];
    if (!ch->active) return;

    PIO pio = (ch->pio_index == 0) ? pio0 : pio1;
    for (uint8_t i = 0; i < len; i++) {
        uart_tx_program_putc(pio, ch->sm_tx, (char)buf[i]);
    }

    ch->waiting_ack  = true;
    ch->last_ack_ms  = to_ms_since_boot(get_absolute_time());
}

void slave_uart_poll(void) {
    for (uint8_t i = 0; i < SLAVE_MAX_CHANNELS; i++) {
        slave_channel_t *ch = &channels[i];
        if (!ch->active) continue;

        PIO pio = (ch->pio_index == 0) ? pio0 : pio1;
        int byte;
        while ((byte = uart_rx_program_getc(pio, ch->sm_rx)) >= 0) {
            ack_parser_feed(&ack_parsers[i], (uint8_t)byte);
        }
    }
}

bool slave_uart_get_ack(uint8_t slave_id, proto_status_t *status_out) {
    if (slave_id >= SLAVE_MAX_CHANNELS) return false;
    ack_parser_t *p = &ack_parsers[slave_id];
    if (p->ready) {
        if (status_out) *status_out = p->result_status;
        p->ready = false;
        channels[slave_id].waiting_ack = false;
        return true;
    }
    return false;
}

bool slave_uart_ack_timed_out(uint8_t slave_id) {
    if (slave_id >= SLAVE_MAX_CHANNELS) return false;
    slave_channel_t *ch = &channels[slave_id];
    if (!ch->waiting_ack) return false;
    uint32_t now = to_ms_since_boot(get_absolute_time());
    return (now - ch->last_ack_ms) > PROTO_SLAVE_ACK_TIMEOUT_MS;
}
