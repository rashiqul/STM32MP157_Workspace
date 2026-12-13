/**
 * @file    rproc.c
 * @brief   Linux remoteproc helpers for the Cortex-M4.
 */
#include "rproc/rproc.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const state_names[] = {
    [RPROC_STATE_UNKNOWN] = "unknown",     [RPROC_STATE_OFFLINE] = "offline",
    [RPROC_STATE_SUSPENDED] = "suspended", [RPROC_STATE_RUNNING] = "running",
    [RPROC_STATE_CRASHED] = "crashed",     [RPROC_STATE_DELETED] = "deleted",
    [RPROC_STATE_ATTACHED] = "attached",   [RPROC_STATE_DETACHED] = "detached",
};

#define STATE_COUNT (sizeof(state_names) / sizeof(state_names[0]))

rproc_state_t rproc_state_parse(const char *text)
{
    if (text == NULL) {
        return RPROC_STATE_UNKNOWN;
    }
    size_t len = strlen(text);
    while (len > 0U && isspace((unsigned char)text[len - 1U])) {
        len--;
    }
    for (size_t i = 1U; i < STATE_COUNT; i++) {
        if (strlen(state_names[i]) == len && strncmp(text, state_names[i], len) == 0) {
            return (rproc_state_t)i;
        }
    }
    return RPROC_STATE_UNKNOWN;
}

const char *rproc_state_name(rproc_state_t state)
{
    return ((size_t)state < STATE_COUNT) ? state_names[state] : state_names[RPROC_STATE_UNKNOWN];
}

static int read_attr(const char *sysfs_dir, const char *attr, char *buf, size_t size)
{
    if (buf == NULL || size == 0U) {
        return -1;
    }
    buf[0] = '\0';
    if (sysfs_dir == NULL) {
        return -1;
    }

    char path[512];
    int n = snprintf(path, sizeof(path), "%s/%s", sysfs_dir, attr);
    if (n < 0 || (size_t)n >= sizeof(path)) {
        return -1;
    }
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return -1;
    }
    const int ok = (fgets(buf, (int)size, f) != NULL);
    fclose(f);
    if (!ok) {
        buf[0] = '\0';
        return -1;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 0;
}

rproc_state_t rproc_read_state(const char *sysfs_dir)
{
    char buf[32];
    return (read_attr(sysfs_dir, "state", buf, sizeof(buf)) == 0) ? rproc_state_parse(buf)
                                                                  : RPROC_STATE_UNKNOWN;
}

int rproc_read_firmware(const char *sysfs_dir, char *buf, size_t size)
{
    return read_attr(sysfs_dir, "firmware", buf, size);
}
