#ifndef SLAVE_UART_H
#define SLAVE_UART_H

#include <stdint.h>
#include <stdbool.h>
#include "protocol.h"

/*
 * slave_uart — PIO UART channel management for master→slave communication.
 *
 * Each slave is assigned a dedicated PIO state machine pair (TX + RX).
 * The RP2040 has 2 PIO blocks × 4 state machines = 8 pairs maximum,
 * supporting up to 4 slaves with TX+RX each (or 8 TX-only if ACK is not needed).
 *
 * Pin layout (default, can be overridden via SLAVE_TX_PIN_BASE):
 *   Slave 0: TX=GP4,  RX=GP5
 *   Slave 1: TX=GP6,  RX=GP7
 *   Slave 2: TX=GP8,  RX=GP9
 *   Slave 3: TX=GP10, RX=GP11
 *   (add more as needed, up to GP28)
 */

#define SLAVE_UART_BAUD        115200u
#define SLAVE_TX_PIN_BASE      4u   /* GP4 = TX for slave 0; increments by 2 per slave */
#define SLAVE_MAX_CHANNELS     4u   /* increase if more PIO SMs are allocated */

/* Receive ring buffer size (bytes) per slave */
#define SLAVE_RX_BUF_SIZE      64u

typedef struct {
    uint8_t  id;           /* slave index 0..N-1 */
    bool     active;       /* channel initialised */

    /* PIO resources */
    uint     pio_index;    /* 0=pio0, 1=pio1 */
    uint     sm_tx;
    uint     sm_rx;
    uint     tx_pin;
    uint     rx_pin;

    /* Receive ring buffer */
    uint8_t  rx_buf[SLAVE_RX_BUF_SIZE];
    uint8_t  rx_head;
    uint8_t  rx_tail;

    /* Last ACK tracking */
    uint32_t last_ack_ms;
    bool     waiting_ack;
    uint8_t  last_cmd;
} slave_channel_t;

/* Initialise all slave UART channels */
void slave_uart_init(void);

/* Send a raw byte buffer to a specific slave */
void slave_uart_send(uint8_t slave_id, const uint8_t *buf, uint8_t len);

/* Poll RX FIFOs — call each iteration of the main loop */
void slave_uart_poll(void);

/* Returns true if a complete ACK packet was received for slave_id since last call */
bool slave_uart_get_ack(uint8_t slave_id, proto_status_t *status_out);

/* Returns true if slave_id's ACK has timed out */
bool slave_uart_ack_timed_out(uint8_t slave_id);

#endif /* SLAVE_UART_H */
