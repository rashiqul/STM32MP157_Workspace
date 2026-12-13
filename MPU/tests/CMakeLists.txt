# Host-only unit tests for hardware-independent MPU code (libs/).
add_unit_test(test_rproc rproc/test_rproc.cpp LIBS mpu::rproc)
