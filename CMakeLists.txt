# 
# Copyright (c) 2026 Yuichi Nakamura (@yunkya2)
# 
# The MIT License (MIT)
# 
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
# 
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
# 
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
# 

# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.24)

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
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(PicoSD C CXX ASM)
pico_sdk_init()
add_executable(PicoSD src/main.c src/usb_msc.c src/sd_spi.c src/usb_descriptors.c src/activity_led.c)
target_include_directories(PicoSD PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src)
target_link_libraries(PicoSD pico_stdlib hardware_spi tinyusb_device pico_unique_id)
if(PICO_BOARD MATCHES "_w$")
    target_link_libraries(PicoSD pico_cyw43_arch_none)
endif()
pico_enable_stdio_uart(PicoSD 1)
pico_enable_stdio_usb(PicoSD 0)
pico_set_program_name(PicoSD "PicoSD")
pico_set_program_version(PicoSD "1.0")
pico_add_extra_outputs(PicoSD)

if(NOT PICOSD_COMPANION_BUILD)
    include(ExternalProject)
    set(PICOSD_FIRMWARE_DEPS PicoSD)
    set(PICOSD_COPY_COMMANDS
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_BINARY_DIR}/PicoSD.uf2
            ${CMAKE_CURRENT_BINARY_DIR}/PicoSD-${PICO_BOARD}.uf2)

    foreach(board pico pico_w pico2 pico2_w)
        if(board STREQUAL PICO_BOARD)
            continue()
        endif()
        ExternalProject_Add(PicoSD_${board}
            SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
            BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR}/${board}
            CMAKE_ARGS
                -DPICO_BOARD=${board}
                -DPICOSD_COMPANION_BUILD=ON
            BUILD_ALWAYS TRUE
            BUILD_BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/${board}/PicoSD.uf2
            INSTALL_COMMAND ""
        )
        list(APPEND PICOSD_FIRMWARE_DEPS PicoSD_${board})
        list(APPEND PICOSD_COPY_COMMANDS
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_CURRENT_BINARY_DIR}/${board}/PicoSD.uf2
                ${CMAKE_CURRENT_BINARY_DIR}/PicoSD-${board}.uf2)
    endforeach()

    add_custom_target(PicoSD_firmware ALL
        ${PICOSD_COPY_COMMANDS}
        DEPENDS ${PICOSD_FIRMWARE_DEPS}
        COMMENT "Collecting board-specific UF2 files"
    )
endif()
