#ifndef AMNI_CORE_TRASH_H
#define AMNI_CORE_TRASH_H
#include <stdint.h>
#define AMNI_TRASH_MAX 32u
#define AMNI_TRASH_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char original_path[AMNI_TRASH_PATH_MAX];
    char trash_path[AMNI_TRASH_PATH_MAX];
    uint64_t deleted_ms;
    uint64_t size;
}amni_trash_entry_t;
typedef struct{
    amni_trash_entry_t entries[AMNI_TRASH_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t trashes;
    uint64_t restores;
    uint64_t purges;
    uint64_t bytes_held;
    uint64_t rejected_full;
    uint64_t rejected_orphan;
    uint64_t rejected_collision;
}amni_trash_ctx_t;
void amni_trash_init(amni_trash_ctx_t* ctx);
void amni_trash_advance(amni_trash_ctx_t* ctx, uint64_t delta_ms);
uint32_t amni_trash_send(amni_trash_ctx_t* ctx, const char* original_path, uint64_t size);
amni_trash_entry_t* amni_trash_find(amni_trash_ctx_t* ctx, uint32_t id);
int amni_trash_restore(amni_trash_ctx_t* ctx, uint32_t id, int parent_exists);
int amni_trash_purge(amni_trash_ctx_t* ctx, uint32_t id);
uint32_t amni_trash_empty(amni_trash_ctx_t* ctx);
uint32_t amni_trash_count(const amni_trash_ctx_t* ctx);
#endif
