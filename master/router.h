#ifndef ROUTER_H
#define ROUTER_H

#include "host_serial.h"

/*
 * router — Receives a parsed host packet, builds the master→slave packet
 * (strips TARGET_MASK), and dispatches to matching slaves via slave_uart.
 *
 * Also handles PING/GET_STATUS directly without forwarding.
 */

void router_init(void);

/* Called by host_serial when a complete valid packet is received */
void router_on_host_packet(const host_packet_t *pkt);

/* Poll for slave ACKs and timeouts; forward ACK/NAK back to host */
void router_poll(void);

#endif /* ROUTER_H */
