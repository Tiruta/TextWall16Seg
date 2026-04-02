add_library(shared_proto STATIC
    crc8.c
)

target_include_directories(shared_proto PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)
