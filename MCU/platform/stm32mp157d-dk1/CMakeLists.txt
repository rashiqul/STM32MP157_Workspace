# ******************************************************************************
#  Platform: STM32MP157D-DK1, Cortex-M4 core.
#
#  Owns everything board/device-specific that came from the STM32CubeIDE
#  Templates project (Projects/STM32MP157C-DK2/Templates/STM32CubeIDE/CM4):
#    linker/   RETRAM vectors + MCUSRAM code/data + OpenAMP shared memory
#    startup/  vector table and Reset_Handler
#    src/      SystemInit, newlib syscalls, HSEM peripheral locking, main, task layer,
#              IRQ handlers, HAL MSP init
#    include/  HAL and BSP configuration headers, main.h, app_tasks.h, stm32mp1xx_it.h
#    ipc/      OpenAMP glue (RPMsg to the A7), copied unmodified from STM32CubeMP1
#              Projects/STM32MP157C-DK2/Applications/OpenAMP/OpenAMP_FreeRTOS_echo:
#                openamp.c/.h      libmetal + virtio + RPMsg device setup
#                openamp_conf.h    mailbox, virtual-driver and vring configuration
#                mbox_ipcc.c/.h    IPCC mailbox (needs the global IPCC_HandleTypeDef hipcc)
#                rsc_table.c/.h    resource table read by Linux remoteproc (.resource_table)
#                openamp_log.c/.h  printf -> trace buffer; off (no __LOG_TRACE_IO_):
#                                  newlib printf needs malloc/_sbrk, which we don't provide
#
#  Builds the firmware image cm4_firmware.elf and mcu::platform_ipc for apps that talk
#  to Linux.
# ******************************************************************************
add_library(platform_conf INTERFACE)
target_include_directories(platform_conf INTERFACE include)

stm32cube_add_libs(DEVICE STM32MP157Dxx CONF platform_conf)

set(PLATFORM_LINKER_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/linker/stm32mp157daax_m4_ram.ld")

# OBJECT library: the startup object (vector table) is always linked in.
add_library(platform OBJECT
    startup/startup_stm32mp15xx.s
    src/system_stm32mp1xx.c
    src/syscalls.c
    src/lock_resource.c)
target_link_libraries(platform PUBLIC stm32cube::hal stm32cube::bsp_disco)
target_link_options(platform INTERFACE "-T${PLATFORM_LINKER_SCRIPT}")
set_property(TARGET platform APPEND PROPERTY INTERFACE_LINK_DEPENDS "${PLATFORM_LINKER_SCRIPT}")

# IPC with the A7: OpenAMP middleware + ST glue + VIRT_UART (/dev/ttyRPMSG0 on Linux).
# The glue and virt_uart.c are built together because virt_uart.h includes the glue's
# openamp.h. Vendor code, so built without our warning set.
stm32cube_add_openamp()

add_library(platform_ipc STATIC
    ipc/openamp.c
    ipc/mbox_ipcc.c
    ipc/rsc_table.c
    ipc/openamp_log.c
    "${STM32CUBE_DIR}/Middlewares/Third_Party/OpenAMP/virtual_driver/virt_uart.c")
add_library(mcu::platform_ipc ALIAS platform_ipc)
target_include_directories(platform_ipc PUBLIC
    ipc
    "${STM32CUBE_DIR}/Middlewares/Third_Party/OpenAMP/virtual_driver")
target_link_libraries(platform_ipc PUBLIC stm32cube::openamp stm32cube::hal)
target_compile_options(platform_ipc PRIVATE -w)

# The firmware image: entry point, task layer, IRQ handlers and MSP init live here; the
# feature modules (MCU/apps/*) are libraries linked in below and called from app_tasks.c.
mcu_add_firmware(cm4_firmware
    SOURCES
        src/main.c
        src/app_tasks.c
        src/stm32mp1xx_it.c
        src/stm32mp1xx_hal_msp.c
    INCLUDES
        include
    LIBS
        mcu::rtos
        mcu::blinky
        mcu::sampler)
