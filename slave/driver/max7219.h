#ifndef MAX7219_H
#define MAX7219_H

#include <stdint.h>
#include "protocol.h"

/*
 * max7219 — Daisy-chain driver for MAX7219 in dot-matrix (no-decode) mode.
 *
 * Physical arrangement per display row:
 *   N groups of 4 digits, each group driven by 2 MAX7219s:
 *     IC_TOP  (IC1): top-half segments (7 bits per digit)
 *     IC_BOT  (IC2): bottom-half segments (7 bits per digit)
 *
 *   One row chain = N_GROUPS × 2 ICs  (see MAX7219_PER_ROW in protocol.h)
 *
 *   Daisy chain order (DOUT of each IC connects to DIN of the next):
 *     [IC_TOP_0] → [IC_BOT_0] → [IC_TOP_1] → [IC_BOT_1] → ... → LOAD
 *
 *   The chain index (0-based from the far end) determines how many NOP
 *   frames are prepended/appended when writing to a specific IC.
 *
 * Mandatory initialisation sequence (called once per IC at power-on):
 *   1. SHUTDOWN        = 0x00  (enter shutdown so glitches can't show)
 *   2. DECODE_MODE     = 0x00  (raw segment bits, no BCD decode)
 *   3. DISPLAY_TEST    = 0x00  (test mode off)
 *   4. SCAN_LIMIT      = 0x03  (digits 0–3 only; 4 of 8 DIGIT lines used)
 *   5. INTENSITY       = 0x07  (mid-range default; adjust after RSET calc)
 *   6. Clear all digit registers (DIGIT0–DIGIT3 = 0x00)
 *   7. SHUTDOWN        = 0x01  (normal operation — enable last)
 *
 * ---- MAX7219 register addresses ----------------------------------------
 */

#define MAX7219_REG_NOP          0x00u
#define MAX7219_REG_DIGIT0       0x01u
#define MAX7219_REG_DIGIT1       0x02u
#define MAX7219_REG_DIGIT2       0x03u
#define MAX7219_REG_DIGIT3       0x04u
#define MAX7219_REG_DIGIT4       0x05u  /* unused in this design */
#define MAX7219_REG_DIGIT5       0x06u  /* unused */
#define MAX7219_REG_DIGIT6       0x07u  /* unused */
#define MAX7219_REG_DIGIT7       0x08u  /* unused */
#define MAX7219_REG_DECODE_MODE  0x09u
#define MAX7219_REG_INTENSITY    0x0Au
#define MAX7219_REG_SCAN_LIMIT   0x0Bu
#define MAX7219_REG_SHUTDOWN     0x0Cu
#define MAX7219_REG_DISPLAY_TEST 0x0Fu

/* Number of DIGIT lines actively used per IC (4 digits per 4-digit module) */
#define MAX7219_DIGITS_USED      4u

/* SCAN_LIMIT value for 4 digits (0 = digit 0 only, 3 = digits 0–3) */
#define MAX7219_SCAN_LIMIT_4DIG  0x03u

/* Default intensity (0x00 = min, 0x0F = max) */
#define MAX7219_INTENSITY_DEFAULT 0x07u

/*
 * Chain length = total number of MAX7219 ICs on this row's SPI bus.
 * Imported from protocol.h (MAX7219_PER_ROW).
 */
#define MAX7219_CHAIN_LEN  MAX7219_PER_ROW

/*
 * IC layout within the chain.
 * For group g (0-based): IC_TOP is at chain index (g*2), IC_BOT at (g*2+1).
 * Chain index 0 is the IC farthest from the Pico (last to receive data).
 */
static inline uint8_t max7219_ic_top_index(uint8_t group) {
    return (uint8_t)(group * 2u);
}
static inline uint8_t max7219_ic_bot_index(uint8_t group) {
    return (uint8_t)(group * 2u + 1u);
}

/* ---- API ------------------------------------------------------------- */

/* Initialise the full daisy chain (all ICs). Must be called after spi_bus_init(). */
void max7219_init_chain(void);

/*
 * Write a register to ONE specific IC in the chain.
 * ic_index: 0 = farthest IC (last in shift chain before LOAD).
 */
void max7219_write_ic(uint8_t ic_index, uint8_t reg, uint8_t data);

/* Write the same register/data to ALL ICs in the chain simultaneously */
void max7219_write_all(uint8_t reg, uint8_t data);

/* Set the brightness (0–15) for all ICs in this chain */
void max7219_set_intensity(uint8_t level);

/*
 * Write display data for one 4-digit group.
 * group     : 0-based group index
 * top_data  : array of 4 bytes, one per digit, for IC_TOP (top-half segments)
 * bot_data  : array of 4 bytes, one per digit, for IC_BOT (bottom-half segments)
 *
 * Internally issues two full-chain writes (one for IC_TOP, one for IC_BOT).
 */
void max7219_write_group(uint8_t group,
                          const uint8_t top_data[MAX7219_DIGITS_USED],
                          const uint8_t bot_data[MAX7219_DIGITS_USED]);

/*
 * Write all digit data for the entire row in one batch.
 * top_row: array of SLAVE_DIGITS_PER_ROW bytes (IC1 byte per digit)
 * bot_row: array of SLAVE_DIGITS_PER_ROW bytes (IC2 byte per digit)
 *
 * This issues (MAX7219_CHAIN_LEN × 2) full-chain writes total.
 * Use this for full-row refresh after a buffer update.
 */
void max7219_write_row(const uint8_t *top_row, const uint8_t *bot_row);

#endif /* MAX7219_H */
