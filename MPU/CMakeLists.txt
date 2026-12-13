# ******************************************************************************
#  MPU (Cortex-A7, Linux userspace) project.
#
#  Two build flavours from one tree (see CMakePresets.json):
#    a7-*    cross build with the OpenSTLinux SDK: libs + apps  -> build_mpu/a7-*
#    host*   x64 build: libs + unit tests only                  -> build_mpu/host*
# ******************************************************************************
cmake_minimum_required(VERSION 3.25)
project(stm32mp157_mpu LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../cmake" "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(ws_options)

# Hardware-independent code: builds for both the A7 and the host.
file(GLOB _libs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/libs/*")
foreach(_lib IN LISTS _libs)
    if(EXISTS "${_lib}/CMakeLists.txt")
        add_subdirectory("${_lib}")
    endif()
endforeach()

if(CMAKE_CROSSCOMPILING)
    include(app)
    file(GLOB _apps LIST_DIRECTORIES true CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/apps/*")
    foreach(_app IN LISTS _apps)
        if(EXISTS "${_app}/CMakeLists.txt")
            add_subdirectory("${_app}")
        endif()
    endforeach()
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/CMakeLists.txt")
    include(ws_testing)
    add_subdirectory(tests)
endif()
