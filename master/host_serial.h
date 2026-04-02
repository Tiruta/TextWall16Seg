#ifndef HOST_SERIAL_H
#define HOST_SERIAL_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

/*
 * host_serial — Framing parser for the HOST → MASTER packet stream.
 *
 * Packet format:
 *   [ 0xAA | CMD(1) | TARGET_MASK(2 BE) | LEN(1) | PAYLOAD(LEN) | CRC8(1) ]
 *
 * Call host_serial_poll() each loop iteration; it pulls bytes from the USB-CDC
 * stdio buffer (getchar_timeout_us) and feeds them into the state machine.
 * When a complete valid packet arrives, the registered callback is invoked.
 */

typedef struct {
    uint8_t  cmd;
    uint16_t target_mask;
    uint8_t  len;
    uint8_t  payload[PROTO_MAX_PAYLOAD];
} host_packet_t;

typedef void (*host_packet_cb_t)(const host_packet_t *pkt);

/* Register the callback and start listening */
void host_serial_init(host_packet_cb_t callback);

/* Send a raw ACK/NAK back to the host */
void host_serial_send_ack(uint8_t cmd_echo, proto_status_t status);

/* Call each main loop iteration — non-blocking */
void host_serial_poll(void);

#endif /* HOST_SERIAL_H */
