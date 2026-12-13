# ******************************************************************************
#  firmware.cmake — helper to declare a Cortex-M4 firmware image.
#
#    mcu_add_firmware(<name> SOURCES <...> [INCLUDES <...>] [LIBS <...>])
#
#  Output: <build>/bin/<name>.elf (+ .map). The ELF is what both the debugger
#  (engineering boot) and Linux remoteproc (/lib/firmware) load — the M4 has no flash.
# ******************************************************************************
include_guard(GLOBAL)

function(mcu_add_firmware name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;INCLUDES;LIBS")
    add_executable(${name} ${arg_SOURCES})
    target_include_directories(${name} PRIVATE ${arg_INCLUDES})
    target_link_libraries(${name} PRIVATE platform ${arg_LIBS} ws::warnings)
    set_target_properties(${name} PROPERTIES
        SUFFIX ".elf"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    target_link_options(${name} PRIVATE "-Wl,-Map=${CMAKE_BINARY_DIR}/bin/${name}.map,--cref")
    add_custom_command(TARGET ${name} POST_BUILD
        COMMAND ${CMAKE_SIZE} --format=berkeley "$<TARGET_FILE:${name}>"
        VERBATIM)
endfunction()
