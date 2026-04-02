#ifndef TEXTWALL_PROTOCOL_H
#define TEXTWALL_PROTOCOL_H

#include <stdint.h>

/*
 * TextWall16Seg — Communication Protocol
 *
 * HOST → MASTER (USB-CDC UART, 115200 baud)
 *
 *  [ 0xAA | CMD(1) | TARGET_MASK(2, big-endian) | LEN(1) | PAYLOAD(LEN) | CRC8(1) ]
 *
 *  TARGET_MASK: bitmask of slave IDs (bit 0 = slave 0). 0xFFFF = broadcast.
 *  LEN: byte count of PAYLOAD (0–255).
 *  CRC8: CRC-8/MAXIM over bytes [CMD .. last PAYLOAD byte].
 *
 *
 * MASTER → SLAVE (PIO UART per slave, 115200 baud)
 *
 *  [ 0xAA | CMD(1) | LEN(1) | PAYLOAD(LEN) | CRC8(1) ]
 *
 *  Same framing, TARGET_MASK stripped by master.
 *
 *
 * ACK / NAK (both directions)
 *
 *  [ 0xBB | CMD_ECHO(1) | STATUS(1) | CRC8(1) ]
 */

/* Frame markers */
#define PROTO_SOF   0xAAu
#define PROTO_ACK   0xBBu

/* Maximum slaves supported (also the bit-width of TARGET_MASK) */
#define PROTO_MAX_SLAVES  16u

/* Maximum payload size in bytes */
#define PROTO_MAX_PAYLOAD 255u

/* ---- Command bytes --------------------------------------------------- */
#define CMD_SET_TEXT        0x01u  /* [row][offset][ascii...] */
#define CMD_SET_SCROLL      0x02u  /* [row][dir][speed_ms(2B BE)][ascii...] */
#define CMD_CLEAR           0x03u  /* [row]  — 0xFF = all rows */
#define CMD_SET_BRIGHTNESS  0x04u  /* [row][level 0..15] */
#define CMD_RAW_SEGMENTS    0x05u  /* [row][digit_start][count][ic1,ic2 × count] */
#define CMD_SET_MODE        0x06u  /* [row][mode] */
#define CMD_PING            0x07u  /* no payload */
#define CMD_GET_STATUS      0x08u  /* no payload — slave replies with STATUS_ACK */
#define CMD_RESET           0xFFu  /* no payload */

/* ---- Status codes (ACK/NAK) ----------------------------------------- */
typedef enum {
    STATUS_ACK              = 0x00,
    STATUS_NAK_CRC          = 0x01,
    STATUS_NAK_UNKNOWN_CMD  = 0x02,
    STATUS_NAK_SLAVE_TIMEOUT= 0x03,
    STATUS_NAK_BAD_PARAM    = 0x04,
} proto_status_t;

/* ---- Display modes (used in CMD_SET_MODE payload) -------------------- */
typedef enum {
    DISPLAY_MODE_STATIC      = 0,
    DISPLAY_MODE_SCROLL_LEFT = 1,
    DISPLAY_MODE_SCROLL_RIGHT= 2,
    DISPLAY_MODE_ROTATE      = 3,
} display_mode_t;

/* ---- Scroll direction (used in CMD_SET_SCROLL payload) --------------- */
typedef enum {
    SCROLL_DIR_LEFT  = 0,
    SCROLL_DIR_RIGHT = 1,
} scroll_dir_t;

/* ---- Compile-time display geometry ----------------------------------- */
#ifndef SLAVE_DIGITS_PER_ROW
#define SLAVE_DIGITS_PER_ROW  20u   /* characters per display row */
#endif

#ifndef SLAVE_ROW_COUNT
#define SLAVE_ROW_COUNT       4u    /* rows managed by this slave */
#endif

#ifndef SLAVE_ROW_START
#define SLAVE_ROW_START       0u    /* first row index owned by this slave */
#endif

#ifndef SLAVE_ID
#define SLAVE_ID              0u
#endif

/* 2 MAX7219 ICs per 4-digit group; each group = 4 digits */
#define DIGITS_PER_IC_GROUP   4u
#define ICS_PER_DIGIT_GROUP   2u    /* IC1 = top half, IC2 = bottom half */

/* Total MAX7219 ICs in one row chain */
#define MAX7219_PER_ROW  ((SLAVE_DIGITS_PER_ROW / DIGITS_PER_IC_GROUP) * ICS_PER_DIGIT_GROUP)

/* ACK timeout the master waits for each slave (ms) */
#define PROTO_SLAVE_ACK_TIMEOUT_MS  50u

#endif /* TEXTWALL_PROTOCOL_H */
