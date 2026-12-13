/**
 * @file    rproc.h
 * @brief   Linux remoteproc helpers for the Cortex-M4 (/sys/class/remoteproc/remoteproc<N>).
 *
 * The parsing is pure logic and is unit-tested on x64; the sysfs accessors take the
 * sysfs root as a parameter so tests can point them at a temporary directory.
 */
#ifndef RPROC_RPROC_H
#define RPROC_RPROC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Default sysfs node of the M4 on STM32MP15. */
#define RPROC_M4_SYSFS "/sys/class/remoteproc/remoteproc0"

typedef enum {
    RPROC_STATE_UNKNOWN = 0,
    RPROC_STATE_OFFLINE,
    RPROC_STATE_SUSPENDED,
    RPROC_STATE_RUNNING,
    RPROC_STATE_CRASHED,
    RPROC_STATE_DELETED,
    RPROC_STATE_ATTACHED,
    RPROC_STATE_DETACHED,
} rproc_state_t;

/** Parse a sysfs "state" string (trailing newline/whitespace allowed). */
rproc_state_t rproc_state_parse(const char *text);

/** Name of a state, as the kernel spells it ("unknown" for invalid values). */
const char *rproc_state_name(rproc_state_t state);

/** Read <sysfs_dir>/state. Returns RPROC_STATE_UNKNOWN if it cannot be read. */
rproc_state_t rproc_read_state(const char *sysfs_dir);

/**
 * Read <sysfs_dir>/firmware into @p buf (newline stripped).
 * @return 0 on success, -1 on error (buf is then an empty string if size > 0).
 */
int rproc_read_firmware(const char *sysfs_dir, char *buf, size_t size);

#ifdef __cplusplus
}
#endif

#endif /* RPROC_RPROC_H */
