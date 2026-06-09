#ifndef AMNI_CORE_CLIPBOARD_H
#define AMNI_CORE_CLIPBOARD_H
#include <stdint.h>
#define AMNI_CLIP_MAX_BYTES 65536u
#define AMNI_CLIP_MIME_MAX 64u
#define AMNI_CLIP_KIND_TEXT  1u
#define AMNI_CLIP_KIND_IMAGE 2u
#define AMNI_CLIP_KIND_FILE  3u
#define AMNI_CLIP_KIND_URI_LIST 4u
#define AMNI_CLIP_KIND_CUSTOM 5u
typedef struct{
    uint32_t kind;
    uint32_t in_use;
    uint32_t size;
    uint64_t generation;
    uint32_t owner_pid;
    uint32_t owner_sid;
    uint64_t set_ms;
    char mime[AMNI_CLIP_MIME_MAX];
    uint8_t data[AMNI_CLIP_MAX_BYTES];
}amni_clip_entry_t;
typedef struct{
    amni_clip_entry_t primary;
    amni_clip_entry_t selection;
    uint64_t generation_seq;
    uint64_t now_ms;
    uint64_t sets;
    uint64_t gets;
    uint64_t clears;
    uint64_t rejects;
}amni_clip_ctx_t;
void amni_clip_init(amni_clip_ctx_t* ctx);
int amni_clip_set(amni_clip_ctx_t* ctx, int is_selection, uint32_t kind, const char* mime, const uint8_t* data, uint32_t size, uint32_t owner_pid, uint32_t owner_sid);
int amni_clip_get(amni_clip_ctx_t* ctx, int is_selection, amni_clip_entry_t* out);
int amni_clip_clear(amni_clip_ctx_t* ctx, int is_selection);
uint64_t amni_clip_generation(const amni_clip_ctx_t* ctx, int is_selection);
void amni_clip_advance(amni_clip_ctx_t* ctx, uint64_t delta_ms);
#endif
