/**
 * @file    main.c
 * @brief   hello: first Cortex-A7 Linux app for the STM32MP157D-DK1.
 *
 * Prints the kernel the board runs and the state of the Cortex-M4 as Linux
 * remoteproc sees it. Build with `just build-mpu`, run with `just run-mpu hello`.
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/utsname.h>

#include "rproc/rproc.h"

int main(void)
{
    struct utsname uts;
    if (uname(&uts) != 0) {
        perror("uname");
        return EXIT_FAILURE;
    }
    printf("Hello from the Cortex-A7!\n");
    printf("  host    : %s\n", uts.nodename);
    printf("  kernel  : %s %s (%s)\n", uts.sysname, uts.release, uts.machine);

    char firmware[128];
    const rproc_state_t state = rproc_read_state(RPROC_M4_SYSFS);
    if (rproc_read_firmware(RPROC_M4_SYSFS, firmware, sizeof(firmware)) != 0) {
        snprintf(firmware, sizeof(firmware), "(none)");
    }
    printf("  M4      : %s, firmware %s\n", rproc_state_name(state), firmware);

    return EXIT_SUCCESS;
}
