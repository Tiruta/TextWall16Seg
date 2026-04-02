#ifndef SPI_BUS_H
#define SPI_BUS_H

#include <stdint.h>
#include <stddef.h>

/*
 * spi_bus — Thin wrapper around Pico hardware SPI for MAX7219 daisy chains.
 *
 * The MAX7219 uses SPI mode 0 (CPOL=0, CPHA=0): data clocked on rising edge,
 * idle clock low.  The LOAD (CS) pin is controlled manually as a GPIO because
 * it must stay low for the entire multi-IC chain transfer and go high only once
 * at the very end.  Hardware SPI CS would toggle between bytes.
 *
 * Default pin assignments (override by changing defines or CMake flags):
 *   SPI0 SCK  → GP18
 *   SPI0 MOSI → GP19
 *   SPI0 CS   → GP17  (manual GPIO)
 *   SPI0 MISO → GP16  (not used by MAX7219 but must be claimed)
 *
 * MAX7219 supports up to 10 MHz CLK.  We default to 4 MHz for signal-integrity
 * headroom on long daisy chains.  Level shifters (74HCT125) are required
 * between the 3.3 V Pico outputs and the 5 V MAX7219 inputs.
 */

#ifndef SPI_CLK_HZ
#define SPI_CLK_HZ   4000000u
#endif

#ifndef SPI_PIN_SCK
#define SPI_PIN_SCK  18u
#endif

#ifndef SPI_PIN_MOSI
#define SPI_PIN_MOSI 19u
#endif

#ifndef SPI_PIN_MISO
#define SPI_PIN_MISO 16u
#endif

#ifndef SPI_PIN_CS
#define SPI_PIN_CS   17u
#endif

void spi_bus_init(void);

/* Assert CS low (start of transfer) */
void spi_bus_cs_assert(void);

/* Deassert CS high (latch MAX7219 chain) */
void spi_bus_cs_deassert(void);

/* Write a single 16-bit MAX7219 word (address byte + data byte) */
void spi_bus_write16(uint8_t addr, uint8_t data);

/* Write a raw byte buffer (already-assembled chain payload) */
void spi_bus_write_raw(const uint8_t *buf, size_t len);

#endif /* SPI_BUS_H */
