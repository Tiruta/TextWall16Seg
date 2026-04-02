#ifndef FONT14SEG_H
#define FONT14SEG_H

#include <stdint.h>

/*
 * 14-Segment Font Table
 *
 * Each ASCII character is stored as two bytes:
 *   ic1 — byte written to the IC_TOP (top-half) MAX7219 digit register
 *   ic2 — byte written to the IC_BOT (bottom-half) MAX7219 digit register
 *
 * Standard 14-segment naming (viewed from the front):
 *
 *       aaaa
 *      f    b
 *      f  g1 b
 *       g1g1g1
 *      e  g2 c
 *      e    c
 *       dddd   [dp]
 *
 * Full 14 segments: a, b, c, d, e, f, g1, g2, h, j, k, l, m, n
 * (some datasheets use different labels — match to your physical PCB wiring)
 *
 * IMPORTANT: The bit positions in ic1 and ic2 depend entirely on how the PCB
 * routes MAX7219 SEG outputs to LED segment pins.  The bitmask constants below
 * use a common reference layout.  Verify against your schematic and adjust
 * IC1_SEG_x / IC2_SEG_x defines before building the font table.
 *
 * Reference bit assignment (one common convention):
 *
 *   IC1 (top-half, bits 7..0):
 *     bit 7 = seg_a   (top horizontal)
 *     bit 6 = seg_b   (upper-right vertical)
 *     bit 5 = seg_f   (upper-left vertical)
 *     bit 4 = seg_g1  (left part of middle horizontal)
 *     bit 3 = seg_g2  (right part of middle horizontal)
 *     bit 2 = seg_h   (upper-right diagonal)
 *     bit 1 = seg_j   (upper-left diagonal / upper vertical center)
 *     bit 0 = seg_n   (upper-center vertical)
 *
 *   IC2 (bottom-half, bits 7..0):
 *     bit 7 = seg_c   (lower-right vertical)
 *     bit 6 = seg_d   (bottom horizontal)
 *     bit 5 = seg_e   (lower-left vertical)
 *     bit 4 = seg_k   (lower-right diagonal)
 *     bit 3 = seg_l   (lower-left diagonal)
 *     bit 2 = seg_m   (lower-center vertical)
 *     bit 1 = seg_dp  (decimal point)
 *     bit 0 = (unused — tied to 0)
 */

/* IC1 segment bit positions */
#define IC1_SEG_A   (1u << 7)
#define IC1_SEG_B   (1u << 6)
#define IC1_SEG_F   (1u << 5)
#define IC1_SEG_G1  (1u << 4)
#define IC1_SEG_G2  (1u << 3)
#define IC1_SEG_H   (1u << 2)
#define IC1_SEG_J   (1u << 1)
#define IC1_SEG_N   (1u << 0)

/* IC2 segment bit positions */
#define IC2_SEG_C   (1u << 7)
#define IC2_SEG_D   (1u << 6)
#define IC2_SEG_E   (1u << 5)
#define IC2_SEG_K   (1u << 4)
#define IC2_SEG_L   (1u << 3)
#define IC2_SEG_M   (1u << 2)
#define IC2_SEG_DP  (1u << 1)

/* Convenience: blank (all segments off) */
#define IC1_BLANK   0x00u
#define IC2_BLANK   0x00u

typedef struct {
    uint8_t ic1;  /* top-half MAX7219 byte */
    uint8_t ic2;  /* bottom-half MAX7219 byte */
} seg14_char_t;

/*
 * ASCII font table, indexed by character code (0x00–0x7F).
 * Characters outside printable ASCII range are rendered as space.
 */
extern const seg14_char_t font14seg_table[128];

/* Lookup a character; returns blank glyph for out-of-range codes */
static inline seg14_char_t font14seg_get(uint8_t ascii) {
    if (ascii >= 128u) ascii = ' ';
    return font14seg_table[ascii];
}

#endif /* FONT14SEG_H */
