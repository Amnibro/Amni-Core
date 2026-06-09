#ifndef AMNI_CORE_RAID_H
#define AMNI_CORE_RAID_H
#include <stdint.h>
#define AMNI_RAID_ARRAYS_MAX 4u
#define AMNI_RAID_DEVICES_MAX 8u
#define AMNI_RAID_NAME_MAX 32u
#define AMNI_RAID_LEVEL_0 0u
#define AMNI_RAID_LEVEL_1 1u
#define AMNI_RAID_LEVEL_5 5u
#define AMNI_RAID_STATE_HEALTHY 0u
#define AMNI_RAID_STATE_DEGRADED 1u
#define AMNI_RAID_STATE_FAILED 2u
typedef struct{
    uint32_t in_use;
    uint32_t device_id;
    uint64_t size_bytes;
    uint32_t failed;
}amni_raid_device_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_RAID_NAME_MAX];
    uint32_t level;
    uint32_t chunk_size_kb;
    amni_raid_device_t devices[AMNI_RAID_DEVICES_MAX];
    uint32_t device_count;
    uint32_t state;
    uint64_t total_bytes;
}amni_raid_array_t;
typedef struct{
    amni_raid_array_t arrays[AMNI_RAID_ARRAYS_MAX];
    uint32_t next_id;
    uint64_t rejected_too_few;
    uint64_t rejected_size_mismatch;
    uint64_t rejected_double_failure;
    uint64_t rejected_bad_level;
    uint64_t total_rebuilds;
}amni_raid_ctx_t;
void amni_raid_init(amni_raid_ctx_t* ctx);
uint32_t amni_raid_create(amni_raid_ctx_t* ctx, const char* name, uint32_t level, uint32_t chunk_kb);
int amni_raid_add_device(amni_raid_ctx_t* ctx, uint32_t id, uint32_t device_id, uint64_t size_bytes);
int amni_raid_assemble(amni_raid_ctx_t* ctx, uint32_t id);
int amni_raid_fail_device(amni_raid_ctx_t* ctx, uint32_t id, uint32_t device_id);
int amni_raid_rebuild(amni_raid_ctx_t* ctx, uint32_t id, uint32_t replacement_device_id, uint64_t size_bytes);
amni_raid_array_t* amni_raid_find(amni_raid_ctx_t* ctx, uint32_t id);
#endif
