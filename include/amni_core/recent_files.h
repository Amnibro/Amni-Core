#ifndef AMNI_CORE_RECENT_FILES_H
#define AMNI_CORE_RECENT_FILES_H
#include <stdint.h>
#define AMNI_RECENT_MAX 32u
#define AMNI_RECENT_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    char path[AMNI_RECENT_PATH_MAX];
    uint64_t accessed_ms;
}amni_recent_entry_t;
typedef struct{
    amni_recent_entry_t entries[AMNI_RECENT_MAX];
    uint32_t count;
    uint64_t now_ms;
    uint64_t pushes;
    uint64_t evictions;
    uint64_t bumps;
}amni_recent_ctx_t;
void amni_recent_init(amni_recent_ctx_t* ctx);
void amni_recent_advance(amni_recent_ctx_t* ctx, uint64_t delta_ms);
int amni_recent_push(amni_recent_ctx_t* ctx, const char* path);
int amni_recent_remove(amni_recent_ctx_t* ctx, const char* path);
const amni_recent_entry_t* amni_recent_at(const amni_recent_ctx_t* ctx, uint32_t pos);
uint32_t amni_recent_count(const amni_recent_ctx_t* ctx);
void amni_recent_clear(amni_recent_ctx_t* ctx);
#endif
