#ifndef AMNI_CORE_TRACKER_H
#define AMNI_CORE_TRACKER_H
#include <stdint.h>
#define AMNI_TR_MAX 32
#define AMNI_TR_PATH_MAX 96
#define AMNI_TR_EXT_MAX 8
typedef struct{
    uint32_t in_use;
    char path[AMNI_TR_PATH_MAX];
    char ext[AMNI_TR_EXT_MAX];
    uint64_t size_bytes;
    uint64_t mtime;
}amni_tr_entry_t;
typedef struct{
    amni_tr_entry_t entries[AMNI_TR_MAX];
    uint64_t indexes;
    uint64_t removes;
    uint64_t lookups;
    uint64_t rejected_dup_path;
    uint64_t rejected_empty_path;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_tr_ctx_t;
void amni_tr_init(amni_tr_ctx_t* ctx);
int amni_tr_index(amni_tr_ctx_t* ctx, const char* path, const char* ext, uint64_t size, uint64_t mtime);
int amni_tr_remove(amni_tr_ctx_t* ctx, const char* path);
uint32_t amni_tr_count_ext(amni_tr_ctx_t* ctx, const char* ext);
uint32_t amni_tr_count(const amni_tr_ctx_t* ctx);
#endif
