#ifndef CMD_HANDLER_H
#define CMD_HANDLER_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

/*
 * cmd_handler — UART packet parser and command dispatcher for the slave.
 *
 * Packet format received from master:
 *   [ 0xAA | CMD(1) | LEN(1) | PAYLOAD(LEN) | CRC8(1) ]
 *
 * After parsing, each command is dispatched to display_manager or
 * scroll_engine as appropriate.  An ACK or NAK is sent back to the master
 * over the same UART.
 *
 * cmd_handler_poll() must be called every main loop iteration.
 */

/* UART used for master↔slave communication on the slave side.
 * UART1 default: TX=GP4, RX=GP5.  Adjust pins in main.c if needed. */
#ifndef SLAVE_UART_INST
#define SLAVE_UART_INST  uart1
#endif

#ifndef SLAVE_UART_TX_PIN
#define SLAVE_UART_TX_PIN  4u
#endif

#ifndef SLAVE_UART_RX_PIN
#define SLAVE_UART_RX_PIN  5u
#endif

#ifndef SLAVE_UART_BAUD_RATE
#define SLAVE_UART_BAUD_RATE  115200u
#endif

/* Receive ring buffer size */
#define CMD_RX_BUF_SIZE  256u

void cmd_handler_init(void);

/* Non-blocking poll — call every main loop iteration */
void cmd_handler_poll(void);

#endif /* CMD_HANDLER_H */
