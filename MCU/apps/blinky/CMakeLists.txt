# Blinky feature module: LED7 heartbeat. Linked into the firmware image and called
# from platform/stm32mp157d-dk1/src/app_tasks.c.
add_library(blinky STATIC src/blinky.c)
add_library(mcu::blinky ALIAS blinky)
target_include_directories(blinky PUBLIC include)
target_link_libraries(blinky PUBLIC mcu::heartbeat PRIVATE stm32cube::bsp_disco ws::warnings)
