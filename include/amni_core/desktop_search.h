#ifndef AMNI_CORE_DESKTOP_SEARCH_H
#define AMNI_CORE_DESKTOP_SEARCH_H
#include <stdint.h>
#define AMNI_DSEARCH_INDEX_MAX 256u
#define AMNI_DSEARCH_PATH_MAX 96u
#define AMNI_DSEARCH_RESULTS_MAX 32u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char path[AMNI_DSEARCH_PATH_MAX];
    uint64_t size;
}amni_dsearch_entry_t;
typedef struct{
    amni_dsearch_entry_t entries[AMNI_DSEARCH_INDEX_MAX];
    uint32_t next_id;
    uint64_t indexes;
    uint64_t removes;
    uint64_t queries;
    uint64_t rejected_full;
    uint64_t rejected_dup;
}amni_dsearch_ctx_t;
void amni_dsearch_init(amni_dsearch_ctx_t* ctx);
uint32_t amni_dsearch_index(amni_dsearch_ctx_t* ctx, const char* path, uint64_t size);
int amni_dsearch_remove_path(amni_dsearch_ctx_t* ctx, const char* path);
uint32_t amni_dsearch_query(amni_dsearch_ctx_t* ctx, const char* needle, uint32_t* out_ids, uint32_t out_max);
uint32_t amni_dsearch_count(const amni_dsearch_ctx_t* ctx);
#endif
