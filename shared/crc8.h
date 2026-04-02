#ifndef TEXTWALL_CRC8_H
#define TEXTWALL_CRC8_H

#include <stdint.h>
#include <stddef.h>

/*
 * CRC-8/MAXIM (also known as CRC-8/1-Wire)
 *   Poly : 0x31 (reversed: 0x8C)
 *   Init : 0x00
 *   RefIn: true   (process LSB first)
 *   RefOut: true
 *   XorOut: 0x00
 */
uint8_t crc8_maxim(const uint8_t *data, size_t len);

#endif /* TEXTWALL_CRC8_H */
