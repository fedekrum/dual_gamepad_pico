cmake_minimum_required(VERSION 3.13)

# Point this to your local pico-sdk
if (NOT DEFINED PICO_SDK_PATH)
    message(FATAL_ERROR "PICO_SDK_PATH not set. Please set it to your pico-sdk path.")
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(dual_gamepad_pico C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(dual_gamepad
    main.c
    usb_descriptors.c
)

target_include_directories(dual_gamepad PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(dual_gamepad
    pico_stdlib
    tinyusb_device
    tinyusb_board
)

pico_enable_stdio_usb(dual_gamepad 0)
pico_enable_stdio_uart(dual_gamepad 0)

pico_add_extra_outputs(dual_gamepad)
