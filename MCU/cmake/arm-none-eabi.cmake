# ******************************************************************************
#  arm-none-eabi.cmake — CMake toolchain file for the STM32MP157 Cortex-M4.
#
#  Toolchain lookup order:
#    1. -DARM_TOOLCHAIN_DIR=<dir>      (set by the justfile from tools/versions.env)
#    2. $ENV{ARM_TOOLCHAIN_DIR}
#    3. arm-none-eabi-gcc on PATH
#  Core flags mirror the STM32CubeIDE project: cortex-m4, thumb, fpv4-sp-d16, hard float.
# ******************************************************************************
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

if(NOT ARM_TOOLCHAIN_DIR AND DEFINED ENV{ARM_TOOLCHAIN_DIR})
    set(ARM_TOOLCHAIN_DIR "$ENV{ARM_TOOLCHAIN_DIR}")
endif()
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES ARM_TOOLCHAIN_DIR)

if(ARM_TOOLCHAIN_DIR)
    set(_bin "${ARM_TOOLCHAIN_DIR}/bin/")
    if(NOT EXISTS "${_bin}arm-none-eabi-gcc")
        message(FATAL_ERROR "arm-none-eabi-gcc not found in ${_bin} — run `just setup`")
    endif()
else()
    set(_bin "")
endif()

set(CMAKE_C_COMPILER   "${_bin}arm-none-eabi-gcc")
set(CMAKE_CXX_COMPILER "${_bin}arm-none-eabi-g++")
set(CMAKE_ASM_COMPILER "${_bin}arm-none-eabi-gcc")
set(CMAKE_OBJCOPY      "${_bin}arm-none-eabi-objcopy" CACHE FILEPATH "")
set(CMAKE_SIZE         "${_bin}arm-none-eabi-size"    CACHE FILEPATH "")

# No OS: test the compiler with a static library instead of a linked executable.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_cpu "-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard")
set(CMAKE_C_FLAGS_INIT   "${_cpu} -ffunction-sections -fdata-sections -fstack-usage")
set(CMAKE_CXX_FLAGS_INIT "${_cpu} -ffunction-sections -fdata-sections -fno-exceptions -fno-rtti")
set(CMAKE_ASM_FLAGS_INIT "${_cpu} -x assembler-with-cpp")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${_cpu} --specs=nano.specs -Wl,--gc-sections -Wl,--print-memory-usage")

set(CMAKE_C_FLAGS_DEBUG_INIT   "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE_INIT "-Os -g")
set(CMAKE_ASM_FLAGS_DEBUG_INIT "-g3")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
