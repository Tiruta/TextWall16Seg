#include "max7219.h"
#include "spi_bus.h"
#include "pico/stdlib.h"

#include <string.h>

/*
 * Daisy-chain write primitive.
 *
 * To write (reg, data) to IC at chain index `target` in a chain of `chain_len`:
 *   - Chain index 0 is farthest from the Pico (last IC in the physical chain).
 *   - Data shifts through the chain: first byte sent ends up in the last IC.
 *   - So we send (chain_len - 1 - target) NOP frames first, then the target
 *     frame, then (target) NOP frames.
 *
 * Total frame count = chain_len (constant).  After CS high (LOAD), each IC
 * latches its own 16-bit word simultaneously.
 */
static void chain_write_one(uint8_t target, uint8_t reg, uint8_t data) {
    uint8_t buf[MAX7219_CHAIN_LEN * 2];
    uint8_t idx = 0;

    /* Leading NOPs (for ICs that come after `target` in physical chain order) */
    uint8_t leading = (uint8_t)(MAX7219_CHAIN_LEN - 1u - target);
    for (uint8_t i = 0; i < leading; i++) {
        buf[idx++] = MAX7219_REG_NOP;
        buf[idx++] = 0x00;
    }

    /* The target IC's register write */
    buf[idx++] = reg;
    buf[idx++] = data;

    /* Trailing NOPs (for ICs before `target` in physical chain order) */
    for (uint8_t i = 0; i < target; i++) {
        buf[idx++] = MAX7219_REG_NOP;
        buf[idx++] = 0x00;
    }

    spi_bus_cs_assert();
    spi_bus_write_raw(buf, idx);
    spi_bus_cs_deassert();
}

/*
 * Broadcast write: send (reg, data) to ALL ICs simultaneously.
 * Sends chain_len copies of (reg, data) in a single CS-asserted transfer.
 */
static void chain_write_all(uint8_t reg, uint8_t data) {
    uint8_t buf[MAX7219_CHAIN_LEN * 2];
    for (uint8_t i = 0; i < MAX7219_CHAIN_LEN; i++) {
        buf[i * 2]     = reg;
        buf[i * 2 + 1] = data;
    }
    spi_bus_cs_assert();
    spi_bus_write_raw(buf, sizeof(buf));
    spi_bus_cs_deassert();
}

/* ---- Public API ------------------------------------------------------ */

void max7219_init_chain(void) {
    /*
     * Full initialisation sequence — order matters.
     * Each step broadcasts to all ICs simultaneously.
     */

    /* 1. Enter shutdown mode first (safe default) */
    chain_write_all(MAX7219_REG_SHUTDOWN, 0x00);

    /* 2. Disable BCD decode — we send raw segment bits */
    chain_write_all(MAX7219_REG_DECODE_MODE, 0x00);

    /* 3. Disable display test mode */
    chain_write_all(MAX7219_REG_DISPLAY_TEST, 0x00);

    /* 4. Set scan limit to digits 0–3 (4 digit lines used per IC) */
    chain_write_all(MAX7219_REG_SCAN_LIMIT, MAX7219_SCAN_LIMIT_4DIG);

    /* 5. Set initial intensity */
    chain_write_all(MAX7219_REG_INTENSITY, MAX7219_INTENSITY_DEFAULT);

    /* 6. Clear all digit registers */
    for (uint8_t d = MAX7219_REG_DIGIT0; d <= MAX7219_REG_DIGIT3; d++) {
        chain_write_all(d, 0x00);
    }

    /* 7. Exit shutdown — enable normal operation (do this last) */
    chain_write_all(MAX7219_REG_SHUTDOWN, 0x01);

    /* Small stabilisation delay */
    sleep_ms(1);
}

void max7219_write_ic(uint8_t ic_index, uint8_t reg, uint8_t data) {
    chain_write_one(ic_index, reg, data);
}

void max7219_write_all(uint8_t reg, uint8_t data) {
    chain_write_all(reg, data);
}

void max7219_set_intensity(uint8_t level) {
    chain_write_all(MAX7219_REG_INTENSITY, level & 0x0F);
}

void max7219_write_group(uint8_t group,
                          const uint8_t top_data[MAX7219_DIGITS_USED],
                          const uint8_t bot_data[MAX7219_DIGITS_USED])
{
    uint8_t ic_top = max7219_ic_top_index(group);
    uint8_t ic_bot = max7219_ic_bot_index(group);

    /* Write one digit register at a time for both ICs in this group.
     * DIGIT0 corresponds to the leftmost digit of this 4-digit module. */
    for (uint8_t d = 0; d < MAX7219_DIGITS_USED; d++) {
        uint8_t reg = (uint8_t)(MAX7219_REG_DIGIT0 + d);
        chain_write_one(ic_top, reg, top_data[d]);
        chain_write_one(ic_bot, reg, bot_data[d]);
    }
}

void max7219_write_row(const uint8_t *top_row, const uint8_t *bot_row) {
    uint8_t n_groups = (uint8_t)(SLAVE_DIGITS_PER_ROW / DIGITS_PER_IC_GROUP);

    for (uint8_t g = 0; g < n_groups; g++) {
        uint8_t ic_top = max7219_ic_top_index(g);
        uint8_t ic_bot = max7219_ic_bot_index(g);
        uint8_t base   = (uint8_t)(g * DIGITS_PER_IC_GROUP);

        for (uint8_t d = 0; d < MAX7219_DIGITS_USED; d++) {
            uint8_t reg = (uint8_t)(MAX7219_REG_DIGIT0 + d);
            chain_write_one(ic_top, reg, top_row[base + d]);
            chain_write_one(ic_bot, reg, bot_row[base + d]);
        }
    }
}
