# ******************************************************************************
#  ws_testing.cmake — host unit testing with GoogleTest.
#
#  GoogleTest is fetched into the build folder (_deps/), never into the source tree.
#  Usage:
#    add_unit_test(<name> <sources...> [LIBS <targets...>])
# ******************************************************************************
include_guard(GLOBAL)

if(CMAKE_CROSSCOMPILING)
    message(FATAL_ERROR "ws_testing.cmake is for host builds only")
endif()

set(WS_GTEST_VERSION "$ENV{GTEST_VERSION}")
if(NOT WS_GTEST_VERSION)
    set(WS_GTEST_VERSION 1.17.0)
endif()

include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/releases/download/v${WS_GTEST_VERSION}/googletest-${WS_GTEST_VERSION}.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    EXCLUDE_FROM_ALL SYSTEM)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)
enable_testing()

function(add_unit_test name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "LIBS")
    add_executable(${name} ${arg_UNPARSED_ARGUMENTS})
    target_link_libraries(${name} PRIVATE ${arg_LIBS} GTest::gtest_main GTest::gmock)
    target_compile_features(${name} PRIVATE cxx_std_17)
    gtest_discover_tests(${name} DISCOVERY_MODE PRE_TEST)
endfunction()
