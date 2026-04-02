#include "router.h"
#include "slave_uart.h"
#include "host_serial.h"
#include "crc8.h"
#include "protocol.h"

#include "pico/stdlib.h"
#include <string.h>
#include <stdio.h>

/* ---- Pending dispatch tracking --------------------------------------- */

/* For each in-flight forwarded command we track which slaves we're waiting on */
#define MAX_PENDING 8

typedef struct {
    bool     active;
    uint8_t  cmd;
    uint16_t pending_mask;  /* bitmask of slaves that haven't ACK'd yet */
    uint16_t timeout_mask;  /* slaves that timed out */
    uint8_t  host_cmd;      /* echo back to host when all done */
} pending_t;

static pending_t s_pending[MAX_PENDING];

static int find_free_pending(void) {
    for (int i = 0; i < MAX_PENDING; i++) {
        if (!s_pending[i].active) return i;
    }
    return -1;
}

/* ---- Build master→slave packet --------------------------------------- */

/* Returns total packet length written into buf */
static uint8_t build_slave_packet(uint8_t *buf, uint8_t cmd,
                                   const uint8_t *payload, uint8_t len)
{
    /* [ 0xAA | CMD | LEN | PAYLOAD... | CRC8 ] */
    uint8_t idx = 0;
    buf[idx++] = PROTO_SOF;
    buf[idx++] = cmd;
    buf[idx++] = len;
    for (uint8_t i = 0; i < len; i++) {
        buf[idx++] = payload[i];
    }
    /* CRC over [CMD, LEN, PAYLOAD...] */
    uint8_t crc = crc8_maxim(&buf[1], (size_t)(idx - 1));
    buf[idx++] = crc;
    return idx;
}

/* ---- Public API ------------------------------------------------------ */

void router_init(void) {
    memset(s_pending, 0, sizeof(s_pending));
}

void router_on_host_packet(const host_packet_t *pkt) {
    /* Handle master-local commands first */
    if (pkt->cmd == CMD_PING) {
        host_serial_send_ack(CMD_PING, STATUS_ACK);
        return;
    }

    if (pkt->cmd == CMD_RESET) {
        /* Forward to all slaves unconditionally */
        uint8_t buf[4];
        uint8_t pkt_len = build_slave_packet(buf, CMD_RESET, NULL, 0);
        for (uint8_t i = 0; i < SLAVE_MAX_CHANNELS; i++) {
            slave_uart_send(i, buf, pkt_len);
        }
        host_serial_send_ack(CMD_RESET, STATUS_ACK);
        return;
    }

    /* Build the slave packet once */
    uint8_t buf[4 + PROTO_MAX_PAYLOAD];
    uint8_t pkt_len = build_slave_packet(buf, pkt->cmd, pkt->payload, pkt->len);

    /* Dispatch to each addressed slave */
    uint16_t mask = pkt->target_mask;
    int pidx = find_free_pending();
    if (pidx >= 0) {
        s_pending[pidx].active       = true;
        s_pending[pidx].cmd          = pkt->cmd;
        s_pending[pidx].pending_mask = 0;
        s_pending[pidx].timeout_mask = 0;
        s_pending[pidx].host_cmd     = pkt->cmd;
    }

    for (uint8_t i = 0; i < SLAVE_MAX_CHANNELS; i++) {
        if (mask & (1u << i)) {
            slave_uart_send(i, buf, pkt_len);
            if (pidx >= 0) {
                s_pending[pidx].pending_mask |= (1u << i);
            }
        }
    }

    /* If no slaves were addressed, ACK immediately */
    if (pidx >= 0 && s_pending[pidx].pending_mask == 0) {
        s_pending[pidx].active = false;
        host_serial_send_ack(pkt->cmd, STATUS_ACK);
    }
}

void router_poll(void) {
    slave_uart_poll();

    for (int pidx = 0; pidx < MAX_PENDING; pidx++) {
        pending_t *p = &s_pending[pidx];
        if (!p->active) continue;

        /* Check each pending slave */
        for (uint8_t i = 0; i < SLAVE_MAX_CHANNELS; i++) {
            if (!(p->pending_mask & (1u << i))) continue;

            proto_status_t st;
            if (slave_uart_get_ack(i, &st)) {
                p->pending_mask &= ~(1u << i);
                if (st != STATUS_ACK) {
                    p->timeout_mask |= (1u << i);
                }
            } else if (slave_uart_ack_timed_out(i)) {
                p->pending_mask &= ~(1u << i);
                p->timeout_mask |= (1u << i);
            }
        }

        /* All slaves resolved */
        if (p->pending_mask == 0) {
            proto_status_t final_st = (p->timeout_mask != 0)
                ? STATUS_NAK_SLAVE_TIMEOUT
                : STATUS_ACK;
            host_serial_send_ack(p->host_cmd, final_st);
            p->active = false;
        }
    }
}
