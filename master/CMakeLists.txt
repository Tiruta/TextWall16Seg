add_executable(master
    main.c
    host_serial.c
    router.c
    slave_uart.c
)

# PIO UART for up to 8 slave channels (no extra hardware needed)
pico_generate_pio_header(master ${CMAKE_CURRENT_LIST_DIR}/uart_tx.pio)
pico_generate_pio_header(master ${CMAKE_CURRENT_LIST_DIR}/uart_rx.pio)

target_include_directories(master PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(master
    pico_stdlib
    hardware_uart
    hardware_pio
    hardware_gpio
    hardware_irq
    shared_proto
)

# Debug printf over USB-CDC (keeps UART0 and UART1 free for slaves)
pico_enable_stdio_usb(master 1)
pico_enable_stdio_uart(master 0)

pico_add_extra_outputs(master)
