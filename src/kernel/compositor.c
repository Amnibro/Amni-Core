#include <string.h>
#include "amni_core/compositor.h"

/* ---- pixel helpers ---- */

static inline uint8_t cp_r(uint32_t p) { return (uint8_t)(p >> 16); }
static inline uint8_t cp_g(uint32_t p) { return (uint8_t)(p >> 8); }
static inline uint8_t cp_b(uint32_t p) { return (uint8_t)(p); }
static inline uint32_t cp_pack(uint8_t r, uint8_t g, uint8_t b) {
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static inline int32_t cp_clamp(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* ---- init ---- */

void amni_comp_init(amni_comp_ctx_t* ctx, uint32_t* output, uint32_t w, uint32_t h) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->output = output;
    ctx->out_w = w;
    ctx->out_h = h;
}

void amni_comp_set_scratch(amni_comp_ctx_t* ctx, uint32_t* buf, uint32_t sz) {
    ctx->scratch = buf;
    ctx->scratch_sz = sz;
}

/* ---- layer management ---- */

int amni_comp_layer_add(amni_comp_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                        int32_t x, int32_t y, uint8_t alpha, amni_blend_mode_t blend) {
    if (ctx->layer_count >= AMNI_COMP_MAX_LAYERS) return -1;
    uint32_t idx = ctx->layer_count++;
    amni_comp_layer_t* l = &ctx->layers[idx];
    memset(l, 0, sizeof(*l));
    l->buffer = buf;
    l->w = w;
    l->h = h;
    l->x = x;
    l->y = y;
    l->alpha = alpha;
    l->visible = 1;
    l->blend = blend;
    l->z_order = (uint8_t)idx;
    return (int)idx;
}

int amni_comp_layer_remove(amni_comp_ctx_t* ctx, uint32_t idx) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].visible = 0;
    ctx->layers[idx].buffer = NULL;
    return 1;
}

int amni_comp_layer_set_alpha(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t alpha) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].alpha = alpha;
    return 1;
}

int amni_comp_layer_set_visible(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t visible) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].visible = visible;
    return 1;
}

int amni_comp_layer_set_blur(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t passes) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].blur_radius = passes > 5 ? 5 : passes;
    return 1;
}

int amni_comp_layer_set_glow(amni_comp_ctx_t* ctx, uint32_t idx,
                              uint32_t color, uint8_t intensity) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].glow_enabled = 1;
    ctx->layers[idx].glow_color = color;
    ctx->layers[idx].glow_intensity = intensity;
    return 1;
}

int amni_comp_layer_set_pos(amni_comp_ctx_t* ctx, uint32_t idx, int32_t x, int32_t y) {
    if (idx >= ctx->layer_count) return 0;
    ctx->layers[idx].x = x;
    ctx->layers[idx].y = y;
    return 1;
}

/* ---- sorting by z_order (simple insertion sort for max 8 layers) ---- */

static void sort_layers(uint32_t* order, const amni_comp_layer_t* layers, uint32_t n) {
    uint32_t i, j;
    for (i = 0; i < n; i++) order[i] = i;
    for (i = 1; i < n; i++) {
        uint32_t key = order[i];
        j = i;
        while (j > 0 && layers[order[j - 1]].z_order > layers[key].z_order) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = key;
    }
}

/* ---- blend a single source pixel onto destination ---- */

static inline void blend_normal(uint32_t* dst, uint32_t src, uint8_t alpha) {
    uint8_t dr = cp_r(*dst), dg = cp_g(*dst), db = cp_b(*dst);
    uint8_t sr = cp_r(src), sg = cp_g(src), sb = cp_b(src);
    int32_t a = (int32_t)alpha;
    int32_t inv = 255 - a;
    uint8_t or_ = (uint8_t)((sr * a + dr * inv) / 255);
    uint8_t og  = (uint8_t)((sg * a + dg * inv) / 255);
    uint8_t ob  = (uint8_t)((sb * a + db * inv) / 255);
    *dst = cp_pack(or_, og, ob);
}

static inline void blend_additive(uint32_t* dst, uint32_t src, uint8_t alpha) {
    int32_t dr = (int32_t)cp_r(*dst), dg = (int32_t)cp_g(*dst), db = (int32_t)cp_b(*dst);
    int32_t sr = (int32_t)cp_r(src), sg = (int32_t)cp_g(src), sb = (int32_t)cp_b(src);
    int32_t a = (int32_t)alpha;
    dr = cp_clamp(dr + sr * a / 255, 0, 255);
    dg = cp_clamp(dg + sg * a / 255, 0, 255);
    db = cp_clamp(db + sb * a / 255, 0, 255);
    *dst = cp_pack((uint8_t)dr, (uint8_t)dg, (uint8_t)db);
}

static inline void blend_multiply(uint32_t* dst, uint32_t src, uint8_t alpha) {
    int32_t dr = (int32_t)cp_r(*dst), dg = (int32_t)cp_g(*dst), db = (int32_t)cp_b(*dst);
    int32_t sr = (int32_t)cp_r(src), sg = (int32_t)cp_g(src), sb = (int32_t)cp_b(src);
    int32_t a = (int32_t)alpha;
    int32_t inv = 255 - a;
    /* multiply blend: out = dst * src / 255, then lerp with original by alpha */
    int32_t mr = dr * sr / 255;
    int32_t mg = dg * sg / 255;
    int32_t mb = db * sb / 255;
    dr = (mr * a + dr * inv) / 255;
    dg = (mg * a + dg * inv) / 255;
    db = (mb * a + db * inv) / 255;
    *dst = cp_pack((uint8_t)dr, (uint8_t)dg, (uint8_t)db);
}

/* ---- simple in-place box blur on scratch copy of layer ---- */

static void layer_blur(uint32_t* buf, uint32_t w, uint32_t h,
                       uint32_t* scratch, uint32_t scratch_sz, uint8_t passes) {
    if (!scratch || scratch_sz < w) return;
    uint8_t p;
    for (p = 0; p < passes; p++) {
        uint32_t row, col;
        /* horizontal pass */
        for (row = 0; row < h; row++) {
            uint32_t* line = buf + row * w;
            memcpy(scratch, line, w * sizeof(uint32_t));
            for (col = 0; col < w; col++) {
                uint32_t li = col > 0 ? col - 1 : 0;
                uint32_t ri = col + 1 < w ? col + 1 : w - 1;
                uint32_t lp = scratch[li], cp_ = scratch[col], rp = scratch[ri];
                uint8_t r = (uint8_t)(((int32_t)cp_r(lp) + cp_r(cp_) + cp_r(rp)) / 3);
                uint8_t g = (uint8_t)(((int32_t)cp_g(lp) + cp_g(cp_) + cp_g(rp)) / 3);
                uint8_t b = (uint8_t)(((int32_t)cp_b(lp) + cp_b(cp_) + cp_b(rp)) / 3);
                line[col] = cp_pack(r, g, b);
            }
        }
        /* vertical pass */
        for (col = 0; col < w; col++) {
            for (row = 0; row < h; row++)
                scratch[row] = buf[row * w + col];
            for (row = 0; row < h; row++) {
                uint32_t ti = row > 0 ? row - 1 : 0;
                uint32_t bi = row + 1 < h ? row + 1 : h - 1;
                uint32_t tp = scratch[ti], cp_ = scratch[row], bp = scratch[bi];
                uint8_t r = (uint8_t)(((int32_t)cp_r(tp) + cp_r(cp_) + cp_r(bp)) / 3);
                uint8_t g = (uint8_t)(((int32_t)cp_g(tp) + cp_g(cp_) + cp_g(bp)) / 3);
                uint8_t b = (uint8_t)(((int32_t)cp_b(tp) + cp_b(cp_) + cp_b(bp)) / 3);
                buf[row * w + col] = cp_pack(r, g, b);
            }
        }
    }
}

/* ---- composite all layers ---- */

void amni_comp_composite(amni_comp_ctx_t* ctx) {
    if (!ctx->output) return;

    uint32_t ow = ctx->out_w, oh = ctx->out_h;

    /* clear output to black */
    memset(ctx->output, 0, ow * oh * sizeof(uint32_t));

    /* sort layers by z_order */
    uint32_t order[AMNI_COMP_MAX_LAYERS];
    sort_layers(order, ctx->layers, ctx->layer_count);

    /* blend each layer bottom-to-top */
    uint32_t li;
    for (li = 0; li < ctx->layer_count; li++) {
        amni_comp_layer_t* l = &ctx->layers[order[li]];
        if (!l->visible || !l->buffer) continue;

        /* Apply per-layer blur if requested */
        if (l->blur_radius > 0 && ctx->scratch) {
            layer_blur(l->buffer, l->w, l->h,
                       ctx->scratch, ctx->scratch_sz, l->blur_radius);
        }

        /* Determine visible region */
        int32_t sx0 = 0, sy0 = 0;
        int32_t dx0 = l->x, dy0 = l->y;
        int32_t cw = (int32_t)l->w, ch = (int32_t)l->h;

        if (dx0 < 0) { sx0 = -dx0; dx0 = 0; cw += l->x; }
        if (dy0 < 0) { sy0 = -dy0; dy0 = 0; ch += l->y; }
        if (dx0 + cw > (int32_t)ow) cw = (int32_t)ow - dx0;
        if (dy0 + ch > (int32_t)oh) ch = (int32_t)oh - dy0;
        if (cw <= 0 || ch <= 0) continue;

        /* Blend pixels */
        int32_t row, col;
        for (row = 0; row < ch; row++) {
            for (col = 0; col < cw; col++) {
                uint32_t src_px = l->buffer[(sy0 + row) * (int32_t)l->w + (sx0 + col)];
                uint32_t* dst_px = &ctx->output[(dy0 + row) * (int32_t)ow + (dx0 + col)];

                switch (l->blend) {
                case AMNI_LAYER_ADDITIVE:
                    blend_additive(dst_px, src_px, l->alpha);
                    break;
                case AMNI_LAYER_MULTIPLY:
                    blend_multiply(dst_px, src_px, l->alpha);
                    break;
                case AMNI_LAYER_NORMAL:
                default:
                    blend_normal(dst_px, src_px, l->alpha);
                    break;
                }
            }
        }
    }

    ctx->frame_count++;
    ctx->composite_calls++;
}

/* ---- query ---- */

uint32_t amni_comp_layer_count(const amni_comp_ctx_t* ctx) {
    uint32_t count = 0, i;
    for (i = 0; i < ctx->layer_count; i++) {
        if (ctx->layers[i].visible && ctx->layers[i].buffer)
            count++;
    }
    return count;
}
