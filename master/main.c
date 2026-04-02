#include "pico/stdlib.h"
#include "host_serial.h"
#include "router.h"
#include "slave_uart.h"

#include <stdio.h>

int main(void) {
    stdio_init_all();

    /* Brief delay to let USB-CDC enumerate on the host side */
    sleep_ms(2000);

    slave_uart_init();
    router_init();
    host_serial_init(router_on_host_packet);

    printf("TextWall16Seg master ready\n");

    while (true) {
        host_serial_poll();
        router_poll();
    }

    return 0;
}
