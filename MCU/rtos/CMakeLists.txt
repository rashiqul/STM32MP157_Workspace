# ******************************************************************************
#  rtos — FreeRTOS kernel (vendored in STM32CubeMP1) + fixed-rate task framework.
#    mcu::rtos   scheduler_start(), app_task_{1,20,100,1000}ms() hooks
# ******************************************************************************
add_library(rtos_conf INTERFACE)
target_include_directories(rtos_conf INTERFACE include)

stm32cube_add_freertos(CONF rtos_conf HEAP heap_4)

add_library(rtos STATIC src/scheduler.c src/rtos_port.c)
add_library(mcu::rtos ALIAS rtos)
target_include_directories(rtos PUBLIC include)
target_link_libraries(rtos PUBLIC stm32cube::freertos stm32cube::hal PRIVATE ws::warnings)
