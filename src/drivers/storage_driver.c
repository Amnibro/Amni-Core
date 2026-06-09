#include <string.h>
#include "amni_core/storage_driver.h"
void amni_storage_init(amni_storage_ctx_t* ctx) {
    if (!ctx) return;
    memset(ctx, 0, sizeof(*ctx));
}
int amni_storage_register_device(amni_storage_ctx_t* ctx, uint32_t dev_id, amni_storage_dev_kind_t kind, uint8_t gpu_direct) {
    amni_storage_device_t* dev;
    if (!ctx || ctx->device_count >= AMNI_STORAGE_MAX_DEVICES || kind == AMNI_STORAGE_DEV_UNKNOWN) return 0;
    dev = &ctx->devices[ctx->device_count++];
    dev->dev_id = dev_id;
    dev->kind = kind;
    dev->gpu_direct = gpu_direct ? 1u : 0u;
    dev->active = 1u;
    return 1;
}
int amni_storage_submit_io(amni_storage_ctx_t* ctx, uint32_t dev_id, uint64_t lba, uint32_t blocks, amni_storage_io_kind_t op) {
    amni_storage_io_req_t* req;
    if (!ctx || blocks == 0u || ctx->io_count >= AMNI_STORAGE_MAX_IO) return 0;
    req = &ctx->ioq[ctx->io_tail];
    req->dev_id = dev_id;
    req->lba = lba;
    req->blocks = blocks;
    req->op = op;
    req->dispatched = 0u;
    ctx->io_tail = (ctx->io_tail + 1u) % AMNI_STORAGE_MAX_IO;
    ctx->io_count++;
    return 1;
}
uint32_t amni_storage_dispatch_tick(amni_storage_ctx_t* ctx, uint32_t budget) {
    uint32_t dispatched = 0u;
    if (!ctx || budget == 0u) return 0u;
    while (dispatched < budget && ctx->io_count > 0u) {
        amni_storage_io_req_t* req = &ctx->ioq[ctx->io_head];
        req->dispatched = 1u;
        ctx->io_head = (ctx->io_head + 1u) % AMNI_STORAGE_MAX_IO;
        ctx->io_count--;
        dispatched++;
    }
    return dispatched;
}
int amni_storage_configure_raid(amni_storage_ctx_t* ctx, uint32_t raid_level, uint32_t stripe_kb) {
    if (!ctx || stripe_kb == 0u) return 0;
    ctx->raid_level = raid_level;
    ctx->raid_stripe_kb = stripe_kb;
    return 1;
}
void amni_storage_set_virtualization(amni_storage_ctx_t* ctx, uint8_t enabled) {
    if (!ctx) return;
    ctx->virtualization = enabled ? 1u : 0u;
}