# ******************************************************************************
#  ostl-sdk.cmake — CMake toolchain file for the Cortex-A7 (OpenSTLinux SDK).
#
#  Wraps the SDK's own self-contained toolchain file, so no environment script
#  has to be sourced first. SDK lookup order:
#    1. -DOSTL_SDK_DIR=<dir>   (set by the justfile from tools/versions.env)
#    2. $ENV{OSTL_SDK_DIR}
#  Also points pkg-config at the target sysroot, so pkg_check_modules() finds the
#  board's libraries (libgpiod, systemd, ...).
# ******************************************************************************
if(NOT OSTL_SDK_DIR AND DEFINED ENV{OSTL_SDK_DIR})
    set(OSTL_SDK_DIR "$ENV{OSTL_SDK_DIR}")
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES OSTL_SDK_DIR)

file(GLOB _ostl_toolchain
    "${OSTL_SDK_DIR}/sysroots/x86_64-ostl_sdk-linux/usr/share/cmake/*-ostl-linux-gnueabi-toolchain.cmake")
if(NOT OSTL_SDK_DIR OR NOT _ostl_toolchain)
    message(FATAL_ERROR "OpenSTLinux SDK not found (OSTL_SDK_DIR='${OSTL_SDK_DIR}'). See MPU/README.md.")
endif()
include("${_ostl_toolchain}")

# pkg-config: target .pc files, paths rewritten into the sysroot.
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${CMAKE_SYSROOT}")
set(ENV{PKG_CONFIG_LIBDIR} "${CMAKE_SYSROOT}/usr/lib/pkgconfig:${CMAKE_SYSROOT}/usr/share/pkgconfig")
set(ENV{PKG_CONFIG_PATH} "")
set(PKG_CONFIG_EXECUTABLE "${HOST_SYSROOT}/usr/bin/pkg-config" CACHE FILEPATH "")

set(CMAKE_C_FLAGS_DEBUG_INIT   "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE_INIT "-O2 -g")
set(CMAKE_CXX_FLAGS_DEBUG_INIT   "-Og -g3")
set(CMAKE_CXX_FLAGS_RELEASE_INIT "-O2 -g")
