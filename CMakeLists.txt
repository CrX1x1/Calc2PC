# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(Calc2PC C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(Calc2PC Calc2PC.c )

pico_set_program_name(Calc2PC "Calc2PC")
pico_set_program_version(Calc2PC "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(Calc2PC 1)
pico_enable_stdio_usb(Calc2PC 0)

# Add the standard library to the build
target_link_libraries(Calc2PC
        pico_stdlib)

# Add the standard include files to the build
target_include_directories(Calc2PC PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(Calc2PC 
        pico_stdlib
        pico_cyw43_arch_none
        pico_btstack_ble
        pico_btstack_cyw43
        pico_multicore
        tinyusb_device
        tinyusb_board #finally adding to-calc connectivity
        )
pico_btstack_make_gatt_header(Calc2PC PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/bridge.gatt
        )


pico_add_extra_outputs(Calc2PC)

# quick iteration, only for small
#pico_set_binary_type(Calc2PC no_flash)
# add descriptors
target_sources(Calc2PC PRIVATE usb_descriptors.c)