cmake_minimum_required(VERSION 3.13)

# Pull in the Raspberry Pi Pico SDK.
# Set PICO_SDK_PATH in your environment before running cmake, e.g.:
#   export PICO_SDK_PATH=~/pico/pico-sdk
include(pico_sdk_import.cmake)

project(TextWall16Seg C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# Initialise the Pico SDK
pico_sdk_init()

# Shared protocol library (header-only + crc8 implementation)
add_subdirectory(shared)

# Master Pico firmware (no display, host serial + routing)
add_subdirectory(master)

# Slave configuration defaults (override via cmake -DSLAVE_ID=1 etc.)
if(NOT DEFINED SLAVE_ID)
    set(SLAVE_ID 0)
endif()
if(NOT DEFINED SLAVE_ROW_START)
    set(SLAVE_ROW_START 0)
endif()
if(NOT DEFINED SLAVE_ROW_COUNT)
    set(SLAVE_ROW_COUNT 4)
endif()
if(NOT DEFINED SLAVE_DIGITS_PER_ROW)
    set(SLAVE_DIGITS_PER_ROW 20)
endif()

# Slave Pico firmware (display driver + command handler)
add_subdirectory(slave)
