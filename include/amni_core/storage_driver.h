#ifndef AMNI_CORE_STORAGE_DRIVER_H
#define AMNI_CORE_STORAGE_DRIVER_H
#include <stdint.h>
#define AMNI_STORAGE_MAX_DEVICES 16u
#define AMNI_STORAGE_MAX_IO 256u
typedef enum {
    AMNI_STORAGE_DEV_UNKNOWN = 0,
    AMNI_STORAGE_DEV_NVME,
    AMNI_STORAGE_DEV_HDD
} amni_storage_dev_kind_t;
typedef enum {
    AMNI_STORAGE_IO_READ = 0,
    AMNI_STORAGE_IO_WRITE
} amni_storage_io_kind_t;
typedef struct {
    uint32_t dev_id;
    amni_storage_dev_kind_t kind;
    uint8_t gpu_direct;
    uint8_t active;
} amni_storage_device_t;
typedef struct {
    uint32_t dev_id;
    uint64_t lba;
    uint32_t blocks;
    amni_storage_io_kind_t op;
    uint8_t dispatched;
} amni_storage_io_req_t;
typedef struct {
    amni_storage_device_t devices[AMNI_STORAGE_MAX_DEVICES];
    amni_storage_io_req_t ioq[AMNI_STORAGE_MAX_IO];
    uint32_t device_count;
    uint32_t io_head;
    uint32_t io_tail;
    uint32_t io_count;
    uint32_t raid_level;
    uint32_t raid_stripe_kb;
    uint8_t virtualization;
} amni_storage_ctx_t;
void amni_storage_init(amni_storage_ctx_t* ctx);
int amni_storage_register_device(amni_storage_ctx_t* ctx, uint32_t dev_id, amni_storage_dev_kind_t kind, uint8_t gpu_direct);
int amni_storage_submit_io(amni_storage_ctx_t* ctx, uint32_t dev_id, uint64_t lba, uint32_t blocks, amni_storage_io_kind_t op);
uint32_t amni_storage_dispatch_tick(amni_storage_ctx_t* ctx, uint32_t budget);
int amni_storage_configure_raid(amni_storage_ctx_t* ctx, uint32_t raid_level, uint32_t stripe_kb);
void amni_storage_set_virtualization(amni_storage_ctx_t* ctx, uint8_t enabled);
#endif