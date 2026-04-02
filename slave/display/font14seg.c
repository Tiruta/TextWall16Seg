#include "font14seg.h"

/*
 * 14-Segment ASCII Font Table
 *
 * Each entry: { ic1, ic2 } where each byte's bits map to LED segments
 * as defined by IC1_SEG_x / IC2_SEG_x in font14seg.h.
 *
 * Segment layout reminder:
 *
 *        aaa
 *       f   b
 *       f g1g2 b     <- g1 = left half, g2 = right half of middle bar
 *        g1g2
 *       e g2g1 c     <- note: g2 is to the right of g1 in the lower half
 *       e   c
 *        ddd   dp
 *
 * Diagonal segments: h = upper-right diag, j = upper-left diag (or vert center upper)
 *                    k = lower-right diag, l = lower-left diag
 *                    n = upper vertical center, m = lower vertical center
 *
 * Construction notes:
 *   - 0–9: pure 7-segment style (no diagonals needed)
 *   - A–Z: diagonals used for M, N, V, W, X, Y, Z variants
 *   - Lowercase: same as uppercase for most characters on 14-seg
 *
 * VERIFY these patterns on physical hardware and adjust as needed.
 * The segment bit mapping is wiring-dependent; these are starting values.
 */

/* Helper macro to build an entry cleanly */
#define GLYPH(i1, i2)  { (uint8_t)(i1), (uint8_t)(i2) }

/* Blank (space) */
#define BLANK  GLYPH(IC1_BLANK, IC2_BLANK)

const seg14_char_t font14seg_table[128] = {
    /* 0x00–0x1F: control characters — all blank */
    BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK,  /* 00–07 */
    BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK,  /* 08–0F */
    BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK,  /* 10–17 */
    BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK, BLANK,  /* 18–1F */

    /* 0x20: space */
    BLANK,

    /* 0x21: ! */
    GLYPH(IC1_SEG_B, IC2_SEG_C | IC2_SEG_DP),

    /* 0x22: " */
    GLYPH(IC1_SEG_B | IC1_SEG_F, IC2_BLANK),

    /* 0x23: # — not standard; use cross pattern */
    GLYPH(IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_B | IC1_SEG_N,
          IC2_SEG_D  | IC2_SEG_C   | IC2_SEG_M),

    /* 0x24: $ — S with vertical bar */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_N,
          IC2_SEG_D | IC2_SEG_C | IC2_SEG_M),

    /* 0x25: % — approximate */
    GLYPH(IC1_SEG_H | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_K | IC2_SEG_L),

    /* 0x26: & — not standard; show as 6 */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_D | IC2_SEG_E | IC2_SEG_C),

    /* 0x27: ' */
    GLYPH(IC1_SEG_J, IC2_BLANK),

    /* 0x28: ( */
    GLYPH(IC1_SEG_H, IC2_SEG_K),

    /* 0x29: ) */
    GLYPH(IC1_SEG_J, IC2_SEG_L),

    /* 0x2A: * */
    GLYPH(IC1_SEG_H | IC1_SEG_J | IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_N,
          IC2_SEG_K | IC2_SEG_L | IC2_SEG_M),

    /* 0x2B: + */
    GLYPH(IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_N,
          IC2_SEG_M),

    /* 0x2C: , */
    GLYPH(IC1_BLANK, IC2_SEG_L),

    /* 0x2D: - */
    GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_BLANK),

    /* 0x2E: . */
    GLYPH(IC1_BLANK, IC2_SEG_DP),

    /* 0x2F: / */
    GLYPH(IC1_SEG_H, IC2_SEG_L),

    /* 0x30: 0 */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_H,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E | IC2_SEG_L),

    /* 0x31: 1 */
    GLYPH(IC1_SEG_B | IC1_SEG_H,
          IC2_SEG_C | IC2_SEG_L),

    /* 0x32: 2 */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_D | IC2_SEG_E),

    /* 0x33: 3 */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D),

    /* 0x34: 4 */
    GLYPH(IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C),

    /* 0x35: 5 */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D),

    /* 0x36: 6 */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x37: 7 */
    GLYPH(IC1_SEG_A | IC1_SEG_B,
          IC2_SEG_C),

    /* 0x38: 8 */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x39: 9 */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D),

    /* 0x3A: : */
    GLYPH(IC1_SEG_N, IC2_SEG_M),

    /* 0x3B: ; */
    GLYPH(IC1_SEG_N, IC2_SEG_L),

    /* 0x3C: < */
    GLYPH(IC1_SEG_H, IC2_SEG_K),

    /* 0x3D: = */
    GLYPH(IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_D),

    /* 0x3E: > */
    GLYPH(IC1_SEG_J, IC2_SEG_L),

    /* 0x3F: ? */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_G2,
          IC2_SEG_M),

    /* 0x40: @ — approximate: circle with A inside */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x41: A */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_E),

    /* 0x42: B — looks like 8 with flat right side */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_N,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_M),

    /* 0x43: C */
    GLYPH(IC1_SEG_A | IC1_SEG_F,
          IC2_SEG_D | IC2_SEG_E),

    /* 0x44: D — D shape */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_N,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_M),

    /* 0x45: E */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_D | IC2_SEG_E),

    /* 0x46: F */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_E),

    /* 0x47: G */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x48: H */
    GLYPH(IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_E),

    /* 0x49: I */
    GLYPH(IC1_SEG_A | IC1_SEG_N,
          IC2_SEG_D | IC2_SEG_M),

    /* 0x4A: J */
    GLYPH(IC1_SEG_B,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x4B: K */
    GLYPH(IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_H,
          IC2_SEG_E | IC2_SEG_K),

    /* 0x4C: L */
    GLYPH(IC1_SEG_F,
          IC2_SEG_D | IC2_SEG_E),

    /* 0x4D: M — uses diagonals H and J for centre strokes */
    GLYPH(IC1_SEG_B | IC1_SEG_F | IC1_SEG_H | IC1_SEG_J,
          IC2_SEG_C | IC2_SEG_E),

    /* 0x4E: N — uses diagonals H and K */
    GLYPH(IC1_SEG_B | IC1_SEG_F | IC1_SEG_H,
          IC2_SEG_C | IC2_SEG_E | IC2_SEG_K),

    /* 0x4F: O */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x50: P */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_E),

    /* 0x51: Q */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E | IC2_SEG_K),

    /* 0x52: R */
    GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_E | IC2_SEG_K),

    /* 0x53: S */
    GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2,
          IC2_SEG_C | IC2_SEG_D),

    /* 0x54: T */
    GLYPH(IC1_SEG_A | IC1_SEG_N,
          IC2_SEG_M),

    /* 0x55: U */
    GLYPH(IC1_SEG_B | IC1_SEG_F,
          IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),

    /* 0x56: V — uses diagonals */
    GLYPH(IC1_SEG_F | IC1_SEG_H,
          IC2_SEG_E | IC2_SEG_L),

    /* 0x57: W — uses diagonals */
    GLYPH(IC1_SEG_B | IC1_SEG_F,
          IC2_SEG_C | IC2_SEG_E | IC2_SEG_K | IC2_SEG_L),

    /* 0x58: X — all four diagonals */
    GLYPH(IC1_SEG_H | IC1_SEG_J,
          IC2_SEG_K | IC2_SEG_L),

    /* 0x59: Y — upper diagonals, lower M */
    GLYPH(IC1_SEG_H | IC1_SEG_J,
          IC2_SEG_M),

    /* 0x5A: Z — top, bottom, and cross diagonals */
    GLYPH(IC1_SEG_A | IC1_SEG_H,
          IC2_SEG_D | IC2_SEG_L),

    /* 0x5B: [ */
    GLYPH(IC1_SEG_A | IC1_SEG_N,
          IC2_SEG_D | IC2_SEG_M),

    /* 0x5C: \ */
    GLYPH(IC1_SEG_J, IC2_SEG_K),

    /* 0x5D: ] */
    GLYPH(IC1_SEG_A | IC1_SEG_N,
          IC2_SEG_D | IC2_SEG_M),

    /* 0x5E: ^ */
    GLYPH(IC1_SEG_H | IC1_SEG_J, IC2_BLANK),

    /* 0x5F: _ */
    GLYPH(IC1_BLANK, IC2_SEG_D),

    /* 0x60: ` */
    GLYPH(IC1_SEG_J, IC2_BLANK),

    /* 0x61–0x7A: lowercase a–z (same glyphs as uppercase for 14-seg) */
    /* a */ GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_E),
    /* b */ GLYPH(IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),
    /* c */ GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_D | IC2_SEG_E),
    /* d */ GLYPH(IC1_SEG_B | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),
    /* e */ GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_D | IC2_SEG_E),
    /* f */ GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_E),
    /* g */ GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D),
    /* h */ GLYPH(IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_E),
    /* i */ GLYPH(IC1_BLANK, IC2_SEG_M),
    /* j */ GLYPH(IC1_SEG_B, IC2_SEG_C | IC2_SEG_D),
    /* k */ GLYPH(IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_H, IC2_SEG_E | IC2_SEG_K),
    /* l */ GLYPH(IC1_SEG_F, IC2_SEG_D | IC2_SEG_E),
    /* m */ GLYPH(IC1_SEG_G1 | IC1_SEG_G2 | IC1_SEG_N, IC2_SEG_C | IC2_SEG_E | IC2_SEG_M),
    /* n */ GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_E),
    /* o */ GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),
    /* p */ GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_E),  /* same as F lower */
    /* q */ GLYPH(IC1_SEG_A | IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C),
    /* r */ GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_E),
    /* s */ GLYPH(IC1_SEG_A | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D),
    /* t */ GLYPH(IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_D | IC2_SEG_E),
    /* u */ GLYPH(IC1_BLANK, IC2_SEG_C | IC2_SEG_D | IC2_SEG_E),
    /* v */ GLYPH(IC1_SEG_H, IC2_SEG_L),
    /* w */ GLYPH(IC1_BLANK, IC2_SEG_C | IC2_SEG_E | IC2_SEG_K | IC2_SEG_L),
    /* x */ GLYPH(IC1_SEG_H | IC1_SEG_J, IC2_SEG_K | IC2_SEG_L),
    /* y */ GLYPH(IC1_SEG_B | IC1_SEG_F | IC1_SEG_G1 | IC1_SEG_G2, IC2_SEG_C | IC2_SEG_D),
    /* z */ GLYPH(IC1_SEG_A | IC1_SEG_H, IC2_SEG_D | IC2_SEG_L),

    /* 0x7B: { */
    GLYPH(IC1_SEG_A | IC1_SEG_G1 | IC1_SEG_N, IC2_SEG_D | IC2_SEG_M),

    /* 0x7C: | */
    GLYPH(IC1_SEG_N, IC2_SEG_M),

    /* 0x7D: } */
    GLYPH(IC1_SEG_A | IC1_SEG_G2 | IC1_SEG_N, IC2_SEG_D | IC2_SEG_M),

    /* 0x7E: ~ */
    GLYPH(IC1_SEG_G1 | IC1_SEG_G2, IC2_BLANK),

    /* 0x7F: DEL — blank */
    BLANK,
};
