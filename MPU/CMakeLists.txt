# ******************************************************************************
#  MPU (Cortex-A7, Linux userspace) project — PLACEHOLDER.
#
#  Today: host x64 build of hardware-independent libs + unit tests (-> build_mpu/host*).
#  Later: a7-* presets using the OpenSTLinux SDK toolchain (-> build_mpu/a7-*).
# ******************************************************************************
cmake_minimum_required(VERSION 3.25)
project(stm32mp157_mpu LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake")
include(ws_options)

file(GLOB _libs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/libs/*")
foreach(_lib IN LISTS _libs)
    if(EXISTS "${_lib}/CMakeLists.txt")
        add_subdirectory("${_lib}")
    endif()
endforeach()

if(NOT CMAKE_CROSSCOMPILING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    include(ws_testing)
    add_subdirectory(tests)
endif()
