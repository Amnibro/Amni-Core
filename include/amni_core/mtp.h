#ifndef AMNI_CORE_MTP_H
#define AMNI_CORE_MTP_H
#include <stdint.h>
#define AMNI_MTP_DEV_MAX 4u
#define AMNI_MTP_XFER_MAX 16u
#define AMNI_MTP_NAME_MAX 48u
typedef enum{
    AMNI_MTP_XFER_PENDING=0,
    AMNI_MTP_XFER_ACTIVE=1,
    AMNI_MTP_XFER_DONE=2,
    AMNI_MTP_XFER_CANCELLED=3
}amni_mtp_xfer_state_t;
typedef struct{
    uint32_t in_use;
    uint32_t device_id;
    char name[AMNI_MTP_NAME_MAX];
    uint32_t attached;
}amni_mtp_device_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t device_id;
    uint32_t direction_in;
    uint32_t bytes;
    amni_mtp_xfer_state_t state;
}amni_mtp_xfer_t;
typedef struct{
    amni_mtp_device_t devices[AMNI_MTP_DEV_MAX];
    amni_mtp_xfer_t xfers[AMNI_MTP_XFER_MAX];
    uint32_t next_xfer_id;
    uint64_t attaches;
    uint64_t detaches;
    uint64_t xfers_started;
    uint64_t xfers_done;
    uint64_t xfers_cancelled;
    uint64_t rejected_dup;
    uint64_t rejected_no_device;
}amni_mtp_ctx_t;
void amni_mtp_init(amni_mtp_ctx_t* ctx);
int amni_mtp_attach(amni_mtp_ctx_t* ctx, uint32_t device_id, const char* name);
int amni_mtp_detach(amni_mtp_ctx_t* ctx, uint32_t device_id);
uint32_t amni_mtp_transfer(amni_mtp_ctx_t* ctx, uint32_t device_id, uint32_t direction_in, uint32_t bytes);
int amni_mtp_complete(amni_mtp_ctx_t* ctx, uint32_t xfer_id);
int amni_mtp_cancel(amni_mtp_ctx_t* ctx, uint32_t xfer_id);
amni_mtp_xfer_t* amni_mtp_find_xfer(amni_mtp_ctx_t* ctx, uint32_t xfer_id);
#endif
