/**
 * @file    openamp.h
 * @brief   Host fake of the OpenAMP glue API (platform/.../ipc/openamp.h) and the parts of
 *          open-amp's rpmsg.h that apps/sampler uses, for unit tests.
 *
 * Declarations only; test_sampler.cpp implements them on top of a gmock mock.
 * is_rpmsg_ept_ready() is a static inline in open-amp; here it is a mockable function.
 */
#ifndef FAKE_OPENAMP_H
#define FAKE_OPENAMP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RPMSG_REMOTE 1 /* VIRTIO_DEV_DEVICE in open-amp */

struct rpmsg_endpoint
{
    uint32_t addr;
    uint32_t dest_addr;
};

typedef void (*rpmsg_ns_bind_cb)(void *rdev, const char *name, uint32_t dest);

int MX_OPENAMP_Init(int RPMsgRole, rpmsg_ns_bind_cb ns_bind_cb);
void OPENAMP_check_for_message(void);
unsigned int is_rpmsg_ept_ready(struct rpmsg_endpoint *ept);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_OPENAMP_H */
