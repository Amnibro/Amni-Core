#ifndef AMNI_CORE_FILE_MANAGER_H
#define AMNI_CORE_FILE_MANAGER_H
#include <stdint.h>
#define AMNI_FM_ENTRIES_MAX 64u
#define AMNI_FM_PATH_MAX 96u
#define AMNI_FM_TYPE_FILE 0u
#define AMNI_FM_TYPE_DIR 1u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t type;
    char path[AMNI_FM_PATH_MAX];
    uint64_t size;
    uint64_t mtime_ms;
}amni_fm_entry_t;
typedef struct{
    amni_fm_entry_t entries[AMNI_FM_ENTRIES_MAX];
    uint32_t next_id;
    uint64_t total_bytes;
    uint64_t copies;
    uint64_t moves;
    uint64_t renames;
    uint64_t deletes;
    uint64_t rejected_full;
    uint64_t rejected_dup_path;
    uint64_t rejected_same_path;
    uint64_t rejected_not_found;
}amni_fm_ctx_t;
void amni_fm_init(amni_fm_ctx_t* ctx);
uint32_t amni_fm_create(amni_fm_ctx_t* ctx, const char* path, uint32_t type, uint64_t size);
amni_fm_entry_t* amni_fm_find(amni_fm_ctx_t* ctx, uint32_t id);
amni_fm_entry_t* amni_fm_find_path(amni_fm_ctx_t* ctx, const char* path);
int amni_fm_rename(amni_fm_ctx_t* ctx, uint32_t id, const char* new_path);
int amni_fm_copy(amni_fm_ctx_t* ctx, uint32_t id, const char* dest_path);
int amni_fm_move(amni_fm_ctx_t* ctx, uint32_t id, const char* dest_path);
int amni_fm_delete(amni_fm_ctx_t* ctx, uint32_t id);
uint32_t amni_fm_count(const amni_fm_ctx_t* ctx);
#endif
