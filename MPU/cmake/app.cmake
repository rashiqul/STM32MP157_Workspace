# ******************************************************************************
#  app.cmake — helper to declare a Cortex-A7 Linux application.
#
#    mpu_add_app(<name> SOURCES <...> [INCLUDES <...>] [LIBS <...>])
#
#  Output: <build>/bin/<name>. `just deploy-mpu <name>` copies it to the board.
# ******************************************************************************
include_guard(GLOBAL)

function(mpu_add_app name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;INCLUDES;LIBS")
    add_executable(${name} ${arg_SOURCES})
    target_include_directories(${name} PRIVATE ${arg_INCLUDES})
    target_link_libraries(${name} PRIVATE ${arg_LIBS} ws::warnings)
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endfunction()
