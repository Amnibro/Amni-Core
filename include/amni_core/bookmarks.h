#ifndef AMNI_CORE_BOOKMARKS_H
#define AMNI_CORE_BOOKMARKS_H
#include <stdint.h>
#define AMNI_BM_MAX 32u
#define AMNI_BM_LABEL_MAX 32u
#define AMNI_BM_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char label[AMNI_BM_LABEL_MAX];
    char path[AMNI_BM_PATH_MAX];
}amni_bm_entry_t;
typedef struct{
    amni_bm_entry_t entries[AMNI_BM_MAX];
    uint32_t next_id;
    uint64_t adds;
    uint64_t removes;
    uint64_t renames;
    uint64_t rejected_full;
    uint64_t rejected_dup_path;
    uint64_t rejected_dup_label;
}amni_bm_ctx_t;
void amni_bm_init(amni_bm_ctx_t* ctx);
uint32_t amni_bm_add(amni_bm_ctx_t* ctx, const char* label, const char* path);
amni_bm_entry_t* amni_bm_find(amni_bm_ctx_t* ctx, uint32_t id);
amni_bm_entry_t* amni_bm_find_path(amni_bm_ctx_t* ctx, const char* path);
amni_bm_entry_t* amni_bm_find_label(amni_bm_ctx_t* ctx, const char* label);
int amni_bm_rename(amni_bm_ctx_t* ctx, uint32_t id, const char* new_label);
int amni_bm_remove(amni_bm_ctx_t* ctx, uint32_t id);
uint32_t amni_bm_count(const amni_bm_ctx_t* ctx);
#endif
