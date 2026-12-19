# ******************************************************************************
#  stm32cube.cmake — STM32CubeMP1 (vendored, read-only) as CMake targets.
#
#    stm32cube_add_libs(DEVICE <STM32MP157Dxx> CONF <interface-target>)
#      CONF must provide the include dir holding stm32mp1xx_hal_conf.h and
#      stm32mp15xx_disco_conf.h (the platform owns those).
#
#  Creates:
#    stm32cube::cmsis      CMSIS core + device headers, core/device defines
#    stm32cube::hal        STM32MP1xx HAL (all modules; hal_conf selects, --gc-sections trims)
#    stm32cube::bsp_disco  STM32MP15xx_DISCO BSP (LEDs/buttons) — valid for DK1 and DK2
#
#    stm32cube_add_freertos(...)  -> stm32cube::freertos
#    stm32cube_add_openamp()      -> stm32cube::openamp
# ******************************************************************************
include_guard(GLOBAL)

set(STM32CUBE_DIR "${CMAKE_CURRENT_LIST_DIR}/../third_party/STM32CubeMP1" CACHE PATH "STM32CubeMP1 package")

function(stm32cube_add_libs)
    cmake_parse_arguments(PARSE_ARGV 0 arg "" "DEVICE;CONF" "")
    set(drv "${STM32CUBE_DIR}/Drivers")

    add_library(stm32cube_cmsis INTERFACE)
    add_library(stm32cube::cmsis ALIAS stm32cube_cmsis)
    target_include_directories(stm32cube_cmsis SYSTEM INTERFACE
        "${drv}/CMSIS/Include"
        "${drv}/CMSIS/Device/ST/STM32MP1xx/Include")
    target_compile_definitions(stm32cube_cmsis INTERFACE CORE_CM4 ${arg_DEVICE} USE_HAL_DRIVER)

    file(GLOB hal_src CONFIGURE_DEPENDS "${drv}/STM32MP1xx_HAL_Driver/Src/stm32mp1xx_hal*.c")
    list(FILTER hal_src EXCLUDE REGEX "_template\\.c$")
    add_library(stm32cube_hal STATIC ${hal_src})
    add_library(stm32cube::hal ALIAS stm32cube_hal)
    target_include_directories(stm32cube_hal SYSTEM PUBLIC
        "${drv}/STM32MP1xx_HAL_Driver/Inc"
        "${drv}/STM32MP1xx_HAL_Driver/Inc/Legacy")
    target_link_libraries(stm32cube_hal PUBLIC stm32cube::cmsis ${arg_CONF})
    target_compile_options(stm32cube_hal PRIVATE -w) # vendor code: not ours to warn about

    add_library(stm32cube_bsp_disco STATIC "${drv}/BSP/STM32MP15xx_DISCO/stm32mp15xx_disco.c")
    add_library(stm32cube::bsp_disco ALIAS stm32cube_bsp_disco)
    target_include_directories(stm32cube_bsp_disco SYSTEM PUBLIC "${drv}/BSP/STM32MP15xx_DISCO")
    target_link_libraries(stm32cube_bsp_disco PUBLIC stm32cube::hal)
    target_compile_options(stm32cube_bsp_disco PRIVATE -w)
endfunction()

#    stm32cube_add_freertos(CONF <interface-target> [HEAP heap_4])
#      CONF must provide the include dir holding FreeRTOSConfig.h.
#      Creates stm32cube::freertos (kernel + GCC/ARM_CM4F port + one heap implementation).
function(stm32cube_add_freertos)
    cmake_parse_arguments(PARSE_ARGV 0 arg "" "CONF;HEAP" "")
    if(NOT arg_HEAP)
        set(arg_HEAP heap_4)
    endif()
    set(rtos "${STM32CUBE_DIR}/Middlewares/Third_Party/FreeRTOS/Source")

    add_library(stm32cube_freertos STATIC
        "${rtos}/tasks.c"
        "${rtos}/queue.c"
        "${rtos}/list.c"
        "${rtos}/timers.c"
        "${rtos}/event_groups.c"
        "${rtos}/stream_buffer.c"
        "${rtos}/portable/GCC/ARM_CM4F/port.c"
        "${rtos}/portable/MemMang/${arg_HEAP}.c")
    add_library(stm32cube::freertos ALIAS stm32cube_freertos)
    target_include_directories(stm32cube_freertos SYSTEM PUBLIC
        "${rtos}/include"
        "${rtos}/portable/GCC/ARM_CM4F")
    target_link_libraries(stm32cube_freertos PUBLIC ${arg_CONF})
    target_compile_options(stm32cube_freertos PRIVATE -w)
endfunction()

#    stm32cube_add_openamp()
#      Creates stm32cube::openamp: libmetal (FreeRTOS port) + open-amp (RPMsg remote side),
#      with the source list and defines of ST's OpenAMP_FreeRTOS_echo example.
#      Needs stm32cube::freertos. The ST glue (openamp.c, mbox_ipcc.c, rsc_table.c) and
#      virtual_driver/ (it includes the glue's openamp.h) live in the platform (platform_ipc).
function(stm32cube_add_openamp)
    set(amp "${STM32CUBE_DIR}/Middlewares/Third_Party/OpenAMP")
    set(metal "${amp}/libmetal/lib")

    add_library(stm32cube_openamp STATIC
        "${metal}/device.c"
        "${metal}/init.c"
        "${metal}/io.c"
        "${metal}/log.c"
        "${metal}/shmem.c"
        "${metal}/system/freertos/condition.c"
        "${metal}/system/freertos/freertos_device.c"
        "${metal}/system/freertos/freertos_init.c"
        "${metal}/system/freertos/freertos_io.c"
        "${metal}/system/freertos/freertos_shmem.c"
        "${metal}/system/freertos/template/sys.c"
        "${metal}/system/freertos/time.c"
        "${amp}/open-amp/lib/remoteproc/remoteproc_virtio.c"
        "${amp}/open-amp/lib/rpmsg/rpmsg.c"
        "${amp}/open-amp/lib/rpmsg/rpmsg_virtio.c"
        "${amp}/open-amp/lib/virtio/virtio.c"
        "${amp}/open-amp/lib/virtio/virtqueue.c")
    add_library(stm32cube::openamp ALIAS stm32cube_openamp)
    target_include_directories(stm32cube_openamp SYSTEM PUBLIC
        "${metal}/include"
        "${amp}/open-amp/lib/include")
    # PUBLIC: the libmetal/open-amp headers change shape with these.
    target_compile_definitions(stm32cube_openamp PUBLIC
        METAL_FREERTOS
        METAL_INTERNAL
        METAL_MAX_DEVICE_REGIONS=2
        NO_ATOMIC_64_SUPPORT
        VIRTIO_SLAVE_ONLY)
    target_link_libraries(stm32cube_openamp PUBLIC stm32cube::freertos)
    target_compile_options(stm32cube_openamp PRIVATE -w)
endfunction()
