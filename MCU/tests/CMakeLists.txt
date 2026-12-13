# Host-only unit tests for hardware-independent MCU code (libs/).
add_unit_test(test_heartbeat heartbeat/test_heartbeat.cpp LIBS mcu::heartbeat)
