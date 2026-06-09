#ifndef AMNI_CORE_RYGEL_H
#define AMNI_CORE_RYGEL_H
#include <stdint.h>
#define AMNI_RYGEL_MAX 16u
#define AMNI_RYGEL_ID_MAX 32u
#define AMNI_RYGEL_TITLE_MAX 64u
#define AMNI_RYGEL_PATH_MAX 96u
#define AMNI_RYGEL_KIND_AUDIO 0u
#define AMNI_RYGEL_KIND_VIDEO 1u
#define AMNI_RYGEL_KIND_IMAGE 2u
typedef struct{
    uint32_t in_use;
    uint32_t kind;
    uint64_t size_bytes;
    uint64_t serves;
    char id[AMNI_RYGEL_ID_MAX];
    char title[AMNI_RYGEL_TITLE_MAX];
    char path[AMNI_RYGEL_PATH_MAX];
}amni_rygel_media_t;
typedef struct{
    amni_rygel_media_t items[AMNI_RYGEL_MAX];
    uint64_t shares;
    uint64_t unshares;
    uint64_t plays;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_kind;
    uint64_t rejected_empty_path;
}amni_rygel_ctx_t;
void amni_rygel_init(amni_rygel_ctx_t* ctx);
int amni_rygel_share(amni_rygel_ctx_t* ctx, const char* id, const char* title, const char* path, uint32_t kind, uint64_t size_bytes);
int amni_rygel_unshare(amni_rygel_ctx_t* ctx, const char* id);
int amni_rygel_play(amni_rygel_ctx_t* ctx, const char* id);
uint32_t amni_rygel_count(const amni_rygel_ctx_t* ctx);
uint32_t amni_rygel_count_kind(const amni_rygel_ctx_t* ctx, uint32_t kind);
#endif
