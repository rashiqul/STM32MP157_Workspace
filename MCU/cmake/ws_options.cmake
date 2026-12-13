# ******************************************************************************
#  ws_options.cmake — compile options: warnings, host coverage and sanitizers.
#
#  Provides:
#    ws::warnings        INTERFACE target with the project warning set
#                        (link it PRIVATE to our own code only, never to vendor code)
#  Options (host builds only):
#    WS_COVERAGE=ON      gcov instrumentation
#    WS_SANITIZE=ON      AddressSanitizer + UndefinedBehaviorSanitizer
# ******************************************************************************
include_guard(GLOBAL)

option(WS_COVERAGE "Instrument host build for gcov coverage" OFF)
option(WS_SANITIZE "Build host code with ASan + UBSan" OFF)

if(NOT TARGET ws_warnings)
    add_library(ws_warnings INTERFACE)
    add_library(ws::warnings ALIAS ws_warnings)
    target_compile_options(ws_warnings INTERFACE
        -Wall -Wextra -Wshadow -Wformat=2 -Wdouble-promotion -Wnull-dereference
        $<$<COMPILE_LANGUAGE:C>:-Wstrict-prototypes -Wmissing-prototypes>)
endif()

if(CMAKE_CROSSCOMPILING)
    if(WS_COVERAGE OR WS_SANITIZE)
        message(FATAL_ERROR "WS_COVERAGE / WS_SANITIZE are host-only options")
    endif()
    return()
endif()

if(WS_COVERAGE)
    add_compile_options(--coverage -fno-inline -O0)
    add_link_options(--coverage)
endif()

if(WS_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
