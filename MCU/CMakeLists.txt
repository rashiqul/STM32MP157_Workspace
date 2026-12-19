# ******************************************************************************
#  MCU (Cortex-M4) project.
#
#  Two build flavours from one tree (see CMakePresets.json):
#    cm4-*   cross build: platform + STM32Cube + libs + apps   -> build_mcu/cm4-*/bin/cm4_firmware.elf
#    host*   x86 build:   libs + unit tests (which compile the apps/platform code
#            under test)                                    -> build_x86/{host,coverage}/mcu
# ******************************************************************************
cmake_minimum_required(VERSION 3.25)
project(stm32mp157_mcu LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ws_options)

# Hardware-independent code: builds for both the M4 and the host.
file(GLOB _libs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/libs/*")
foreach(_lib IN LISTS _libs)
    if(EXISTS "${_lib}/CMakeLists.txt")
        add_subdirectory("${_lib}")
    endif()
endforeach()

if(CMAKE_CROSSCOMPILING)
    enable_language(ASM)
    include(stm32cube)
    include(firmware)
    add_subdirectory(platform/stm32mp157d-dk1)
    add_subdirectory(rtos)

    file(GLOB _apps LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/apps/*")
    foreach(_app IN LISTS _apps)
        if(EXISTS "${_app}/CMakeLists.txt")
            add_subdirectory("${_app}")
        endif()
    endforeach()
else()
    enable_language(CXX)
    include(ws_testing)
    add_subdirectory(tests)
endif()
