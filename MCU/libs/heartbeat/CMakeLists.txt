add_library(heartbeat STATIC src/heartbeat.c)
add_library(mcu::heartbeat ALIAS heartbeat)
target_include_directories(heartbeat PUBLIC include)
target_link_libraries(heartbeat PRIVATE ws::warnings)
