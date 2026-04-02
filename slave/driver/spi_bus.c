#include "spi_bus.h"

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"

void spi_bus_init(void) {
    spi_init(spi0, SPI_CLK_HZ);

    /* SPI mode 0: CPOL=0, CPHA=0 */
    spi_set_format(spi0, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    gpio_set_function(SPI_PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(SPI_PIN_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(SPI_PIN_MISO, GPIO_FUNC_SPI);

    /* CS is a manual GPIO — active LOW */
    gpio_init(SPI_PIN_CS);
    gpio_set_dir(SPI_PIN_CS, GPIO_OUT);
    gpio_put(SPI_PIN_CS, 1);  /* idle high */
}

void spi_bus_cs_assert(void) {
    gpio_put(SPI_PIN_CS, 0);
}

void spi_bus_cs_deassert(void) {
    gpio_put(SPI_PIN_CS, 1);
}

void spi_bus_write16(uint8_t addr, uint8_t data) {
    uint8_t buf[2] = { addr, data };
    spi_write_blocking(spi0, buf, 2);
}

void spi_bus_write_raw(const uint8_t *buf, size_t len) {
    spi_write_blocking(spi0, buf, len);
}
