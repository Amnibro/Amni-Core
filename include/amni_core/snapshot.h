#ifndef AMNI_CORE_SNAPSHOT_H
#define AMNI_CORE_SNAPSHOT_H
#include <stdint.h>
#define AMNI_SNAPSHOT_MAX 16u
#define AMNI_SNAPSHOT_NAME_MAX 48u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_SNAPSHOT_NAME_MAX];
    uint32_t parent_id;
    uint64_t created_at_ms;
    uint64_t delta_bytes;
    uint32_t protected_flag;
}amni_snapshot_t;
typedef struct{
    amni_snapshot_t snaps[AMNI_SNAPSHOT_MAX];
    uint32_t next_id;
    uint32_t active_id;
    uint64_t now_ms;
    uint64_t taken;
    uint64_t restored;
    uint64_t deleted_count;
    uint64_t rejected_protected;
    uint64_t rejected_full;
}amni_snapshot_ctx_t;
void amni_snapshot_init(amni_snapshot_ctx_t* ctx);
uint32_t amni_snapshot_take(amni_snapshot_ctx_t* ctx, const char* name, uint64_t delta_bytes);
int amni_snapshot_protect(amni_snapshot_ctx_t* ctx, uint32_t id, uint32_t protect);
int amni_snapshot_restore(amni_snapshot_ctx_t* ctx, uint32_t id);
int amni_snapshot_delete(amni_snapshot_ctx_t* ctx, uint32_t id);
uint32_t amni_snapshot_chain_depth(const amni_snapshot_ctx_t* ctx, uint32_t id);
uint32_t amni_snapshot_count(const amni_snapshot_ctx_t* ctx);
#endif
