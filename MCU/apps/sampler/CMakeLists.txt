# Sampler feature module: samples data every 100 ms and sends it to Linux over RPMsg
# (VIRT_UART, appears on the A7 as /dev/ttyRPMSG0). Linked into the firmware image and
# called from platform/stm32mp157d-dk1/src/app_tasks.c.
#
# The RPMsg transport is mcu::platform_ipc (platform/stm32mp157d-dk1/ipc).
#

add_library(sampler STATIC src/sampler.c)
add_library(mcu::sampler ALIAS sampler)
target_include_directories(sampler PUBLIC include)
target_link_libraries(sampler PRIVATE mcu::platform_ipc ws::warnings)
