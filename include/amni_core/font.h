#ifndef AMNI_CORE_FONT_H
#define AMNI_CORE_FONT_H
#include <stdint.h>
#define AMNI_FONT_MAX 16u
#define AMNI_FONT_NAME_MAX 32u
#define AMNI_FONT_CACHE_SLOTS 256u
#define AMNI_FONT_GLYPH_MAX_BYTES 4096u
typedef struct{
    uint32_t font_id;
    uint32_t codepoint;
    uint32_t size_px;
    uint32_t in_use;
    uint32_t advance_px;
    int32_t bearing_x;
    int32_t bearing_y;
    uint32_t w;
    uint32_t h;
    uint64_t last_used_seq;
    uint8_t bitmap[AMNI_FONT_GLYPH_MAX_BYTES];
}amni_font_glyph_t;
typedef int(*amni_font_render_fn)(uint32_t codepoint, uint32_t size_px, amni_font_glyph_t* out, void* priv);
typedef struct{
    uint32_t id;
    uint32_t in_use;
    uint32_t base_size;
    uint32_t line_height;
    char name[AMNI_FONT_NAME_MAX];
    amni_font_render_fn render;
    void* priv;
}amni_font_t;
typedef struct{
    amni_font_t fonts[AMNI_FONT_MAX];
    uint32_t font_count;
    uint32_t next_id;
    amni_font_glyph_t cache[AMNI_FONT_CACHE_SLOTS];
    uint64_t lru_seq;
    uint64_t hits;
    uint64_t misses;
    uint64_t evictions;
    uint64_t render_fails;
}amni_font_ctx_t;
void amni_font_ctx_init(amni_font_ctx_t* ctx);
uint32_t amni_font_register(amni_font_ctx_t* ctx, const char* name, uint32_t base_size, uint32_t line_height, amni_font_render_fn render, void* priv);
amni_font_t* amni_font_find(amni_font_ctx_t* ctx, uint32_t font_id);
amni_font_t* amni_font_find_name(amni_font_ctx_t* ctx, const char* name);
amni_font_glyph_t* amni_font_get_glyph(amni_font_ctx_t* ctx, uint32_t font_id, uint32_t codepoint, uint32_t size_px);
int amni_font_text_extent(amni_font_ctx_t* ctx, uint32_t font_id, uint32_t size_px, const uint32_t* codepoints, uint32_t n, uint32_t* out_w, uint32_t* out_h);
void amni_font_cache_clear(amni_font_ctx_t* ctx);
#endif
