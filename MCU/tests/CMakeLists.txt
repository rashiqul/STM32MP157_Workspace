# Host-only unit tests for the MCU code.
#   libs/              hardware-independent: tests link the library.
#   apps/, platform/   hardware-bound: the .c under test is compiled into its test, against
#                      fake headers in <test folder>/fakes (listed first, so they shadow the
#                      real HAL/BSP/OpenAMP/FreeRTOS headers) and gmock mocks in the test.
set(MCU_ROOT "${PROJECT_SOURCE_DIR}")
set(PLATFORM_DIR "${MCU_ROOT}/platform/stm32mp157d-dk1")

add_unit_test(test_heartbeat heartbeat/test_heartbeat.cpp LIBS mcu::heartbeat)

# apps/blinky (real heartbeat, mocked BSP)
add_unit_test(test_blinky
    blinky/test_blinky.cpp
    "${MCU_ROOT}/apps/blinky/src/blinky.c"
    LIBS mcu::heartbeat)
target_include_directories(test_blinky PRIVATE
    blinky/fakes
    "${MCU_ROOT}/apps/blinky/include")

# apps/sampler (mocked OpenAMP / VIRT_UART)
add_unit_test(test_sampler
    sampler/test_sampler.cpp
    "${MCU_ROOT}/apps/sampler/src/sampler.c")
target_include_directories(test_sampler PRIVATE
    sampler/fakes
    "${MCU_ROOT}/apps/sampler/include")

# platform main.c (mocked HAL, app_init, scheduler_start). main() never returns, so the
# test's stubs leave it by throwing: rename main and let exceptions unwind through C.
add_unit_test(test_main
    main/test_main.cpp
    "${PLATFORM_DIR}/src/main.c")
target_include_directories(test_main PRIVATE
    main/fakes
    "${PLATFORM_DIR}/include"
    "${MCU_ROOT}/rtos/include")
set_source_files_properties("${PLATFORM_DIR}/src/main.c" PROPERTIES
    COMPILE_DEFINITIONS "main=firmware_main"
    COMPILE_OPTIONS "-fexceptions")

# platform app_tasks.c (mocked blinky, sampler, FreeRTOS tick)
add_unit_test(test_app_tasks
    main/test_app_tasks.cpp
    "${PLATFORM_DIR}/src/app_tasks.c")
target_include_directories(test_app_tasks PRIVATE
    main/fakes
    "${PLATFORM_DIR}/include"
    "${MCU_ROOT}/apps/blinky/include"
    "${MCU_ROOT}/apps/sampler/include"
    "${MCU_ROOT}/rtos/include")
