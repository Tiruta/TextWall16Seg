add_executable(slave
    main.c
    cmd_handler.c
    display/display_manager.c
    display/scroll_engine.c
    display/font14seg.c
    driver/max7219.c
    driver/spi_bus.c
)

target_include_directories(slave PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/display
    ${CMAKE_CURRENT_LIST_DIR}/driver
)

target_link_libraries(slave
    pico_stdlib
    hardware_spi
    hardware_uart
    hardware_gpio
    hardware_irq
    shared_proto
)

# Slave configuration — override per unit at cmake time:
#   cmake -DSLAVE_ID=1 -DSLAVE_ROW_START=4 -DSLAVE_ROW_COUNT=4 ..
target_compile_definitions(slave PRIVATE
    SLAVE_ID=${SLAVE_ID}
    SLAVE_ROW_START=${SLAVE_ROW_START}
    SLAVE_ROW_COUNT=${SLAVE_ROW_COUNT}
    SLAVE_DIGITS_PER_ROW=${SLAVE_DIGITS_PER_ROW}
)

# Debug printf on USB-CDC (slave UART1 used for master comms, UART0 for stdio)
# Disable both here so slave firmware does not compete with comms UART.
pico_enable_stdio_usb(slave 0)
pico_enable_stdio_uart(slave 0)

pico_add_extra_outputs(slave)
