#ifndef AMNI_CORE_THUMBNAILER_H
#define AMNI_CORE_THUMBNAILER_H
#include <stdint.h>
#define AMNI_THUMB_MAX 64u
#define AMNI_THUMB_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char path[AMNI_THUMB_PATH_MAX];
    uint32_t size;
    uint32_t bytes;
    uint64_t last_used_ms;
}amni_thumb_entry_t;
typedef struct{
    amni_thumb_entry_t entries[AMNI_THUMB_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint64_t generates;
    uint64_t hits;
    uint64_t evictions;
}amni_thumb_ctx_t;
void amni_thumb_init(amni_thumb_ctx_t* ctx);
void amni_thumb_advance(amni_thumb_ctx_t* ctx, uint64_t delta_ms);
uint32_t amni_thumb_get_or_make(amni_thumb_ctx_t* ctx, const char* path, uint32_t size, uint32_t bytes);
amni_thumb_entry_t* amni_thumb_find(amni_thumb_ctx_t* ctx, const char* path, uint32_t size);
uint32_t amni_thumb_count(const amni_thumb_ctx_t* ctx);
void amni_thumb_clear(amni_thumb_ctx_t* ctx);
#endif
