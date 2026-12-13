add_library(rproc STATIC src/rproc.c)
add_library(mpu::rproc ALIAS rproc)
target_include_directories(rproc PUBLIC include)
target_link_libraries(rproc PRIVATE ws::warnings)
