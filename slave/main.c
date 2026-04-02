#include "pico/stdlib.h"
#include "hardware/spi.h"

#include "cmd_handler.h"
#include "spi_bus.h"
#include "max7219.h"
#include "display_manager.h"
#include "scroll_engine.h"

int main(void) {
    stdio_init_all();

    /* Initialise SPI and MAX7219 chain first — hardware must be ready before
     * any commands arrive. */
    spi_bus_init();
    max7219_init_chain();

    /* Initialise display state */
    display_manager_init();
    scroll_engine_init();

    /* Start listening for master commands over UART */
    cmd_handler_init();

    while (true) {
        /* Process any incoming UART bytes */
        cmd_handler_poll();

        /* Advance scroll animations */
        scroll_engine_tick();

        /* Flush dirty rows to MAX7219 */
        display_manager_refresh();
    }

    return 0;
}
