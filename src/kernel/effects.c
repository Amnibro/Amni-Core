#include <string.h>
#include "amni_core/effects.h"

/* ---- pixel helpers ---- */

static inline uint8_t px_r(uint32_t p) { return (uint8_t)(p >> 16); }
static inline uint8_t px_g(uint32_t p) { return (uint8_t)(p >> 8); }
static inline uint8_t px_b(uint32_t p) { return (uint8_t)(p); }
static inline uint32_t px_pack(uint8_t r, uint8_t g, uint8_t b) {
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

/* ---- init / config ---- */

void amni_fx_init(amni_fx_ctx_t* ctx) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->config.blur_passes = 2;
    ctx->config.vignette_strength = 80;
    ctx->config.brightness = 0;
    ctx->config.contrast = 128;
    ctx->config.saturation = 128;
}

void amni_fx_set_temp(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h) {
    ctx->temp_buf = buf;
    ctx->temp_w = w;
    ctx->temp_h = h;
}

/* ---- blur ---- */

void amni_fx_blur(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                  int32_t x, int32_t y, int32_t rw, int32_t rh, uint8_t passes) {
    /* clamp region to buffer bounds */
    int32_t x0 = clamp(x, 0, (int32_t)w);
    int32_t y0 = clamp(y, 0, (int32_t)h);
    int32_t x1 = clamp(x + rw, 0, (int32_t)w);
    int32_t y1 = clamp(y + rh, 0, (int32_t)h);
    int32_t region_w = x1 - x0;
    int32_t region_h = y1 - y0;
    if (region_w <= 0 || region_h <= 0) return;

    uint32_t* scratch = NULL;
    int use_temp = (ctx->temp_buf && ctx->temp_w >= (uint32_t)region_w
                    && ctx->temp_h >= (uint32_t)region_h);

    if (use_temp) {
        scratch = ctx->temp_buf;
    }

    uint8_t p;
    for (p = 0; p < passes; p++) {
        int32_t row, col;

        /* horizontal pass */
        for (row = y0; row < y1; row++) {
            uint32_t* line = buf + row * (int32_t)w;
            /* copy row into scratch if available */
            if (scratch) {
                memcpy(scratch, line + x0, (size_t)region_w * sizeof(uint32_t));
                for (col = x0; col < x1; col++) {
                    int32_t li = clamp(col - 1, x0, x1 - 1);
                    int32_t ri = clamp(col + 1, x0, x1 - 1);
                    uint32_t lp = scratch[li - x0];
                    uint32_t cp = scratch[col - x0];
                    uint32_t rp = scratch[ri - x0];
                    uint8_t r = (uint8_t)(((int32_t)px_r(lp) + px_r(cp) + px_r(rp)) / 3);
                    uint8_t g = (uint8_t)(((int32_t)px_g(lp) + px_g(cp) + px_g(rp)) / 3);
                    uint8_t b = (uint8_t)(((int32_t)px_b(lp) + px_b(cp) + px_b(rp)) / 3);
                    line[col] = px_pack(r, g, b);
                }
            } else {
                /* in-place: process left-to-right, slight bias but acceptable */
                for (col = x0; col < x1; col++) {
                    int32_t li = clamp(col - 1, x0, x1 - 1);
                    int32_t ri = clamp(col + 1, x0, x1 - 1);
                    uint32_t lp = line[li];
                    uint32_t cp = line[col];
                    uint32_t rp = line[ri];
                    uint8_t r = (uint8_t)(((int32_t)px_r(lp) + px_r(cp) + px_r(rp)) / 3);
                    uint8_t g = (uint8_t)(((int32_t)px_g(lp) + px_g(cp) + px_g(rp)) / 3);
                    uint8_t b = (uint8_t)(((int32_t)px_b(lp) + px_b(cp) + px_b(rp)) / 3);
                    line[col] = px_pack(r, g, b);
                }
            }
        }

        /* vertical pass */
        for (col = x0; col < x1; col++) {
            if (scratch) {
                /* copy column into scratch */
                for (row = y0; row < y1; row++) {
                    scratch[row - y0] = buf[row * (int32_t)w + col];
                }
                for (row = y0; row < y1; row++) {
                    int32_t ti = clamp(row - 1, y0, y1 - 1);
                    int32_t bi = clamp(row + 1, y0, y1 - 1);
                    uint32_t tp = scratch[ti - y0];
                    uint32_t cp = scratch[row - y0];
                    uint32_t bp = scratch[bi - y0];
                    uint8_t r = (uint8_t)(((int32_t)px_r(tp) + px_r(cp) + px_r(bp)) / 3);
                    uint8_t g = (uint8_t)(((int32_t)px_g(tp) + px_g(cp) + px_g(bp)) / 3);
                    uint8_t b = (uint8_t)(((int32_t)px_b(tp) + px_b(cp) + px_b(bp)) / 3);
                    buf[row * (int32_t)w + col] = px_pack(r, g, b);
                }
            } else {
                for (row = y0; row < y1; row++) {
                    int32_t ti = clamp(row - 1, y0, y1 - 1);
                    int32_t bi = clamp(row + 1, y0, y1 - 1);
                    uint32_t tp = buf[ti * (int32_t)w + col];
                    uint32_t cp = buf[row * (int32_t)w + col];
                    uint32_t bp = buf[bi * (int32_t)w + col];
                    uint8_t r = (uint8_t)(((int32_t)px_r(tp) + px_r(cp) + px_r(bp)) / 3);
                    uint8_t g = (uint8_t)(((int32_t)px_g(tp) + px_g(cp) + px_g(bp)) / 3);
                    uint8_t b = (uint8_t)(((int32_t)px_b(tp) + px_b(cp) + px_b(bp)) / 3);
                    buf[row * (int32_t)w + col] = px_pack(r, g, b);
                }
            }
        }
    }

    ctx->blur_calls++;
}

/* ---- bloom ---- */

void amni_fx_bloom(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                   uint8_t threshold, uint8_t intensity) {
    if (!ctx->temp_buf || ctx->temp_w < w || ctx->temp_h < h) return;

    uint32_t total = w * h;
    uint32_t i;

    /* pass 1: extract bright pixels into temp_buf */
    for (i = 0; i < total; i++) {
        uint32_t p = buf[i];
        uint8_t r = px_r(p), g = px_g(p), b = px_b(p);
        uint8_t mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
        if (mx > threshold) {
            ctx->temp_buf[i] = p;
        } else {
            ctx->temp_buf[i] = px_pack(0, 0, 0);
        }
    }

    /* pass 2: blur the bright pixels */
    {
        amni_fx_ctx_t blur_ctx;
        memset(&blur_ctx, 0, sizeof(blur_ctx));
        amni_fx_blur(&blur_ctx, ctx->temp_buf, w, h, 0, 0, (int32_t)w, (int32_t)h, 2);
    }

    /* pass 3: additive blend back */
    for (i = 0; i < total; i++) {
        uint32_t bp = buf[i];
        uint32_t tp = ctx->temp_buf[i];
        int32_t r = (int32_t)px_r(bp) + (int32_t)px_r(tp) * intensity / 255;
        int32_t g = (int32_t)px_g(bp) + (int32_t)px_g(tp) * intensity / 255;
        int32_t b = (int32_t)px_b(bp) + (int32_t)px_b(tp) * intensity / 255;
        buf[i] = px_pack((uint8_t)clamp(r, 0, 255),
                         (uint8_t)clamp(g, 0, 255),
                         (uint8_t)clamp(b, 0, 255));
    }

    ctx->bloom_calls++;
}

/* ---- glow ---- */

void amni_fx_glow(uint32_t* buf, uint32_t w, uint32_t h,
                  int32_t cx, int32_t cy, int32_t radius, uint32_t color, uint8_t intensity) {
    if (radius <= 0) return;

    int32_t bx0 = clamp(cx - radius, 0, (int32_t)w);
    int32_t by0 = clamp(cy - radius, 0, (int32_t)h);
    int32_t bx1 = clamp(cx + radius, 0, (int32_t)w);
    int32_t by1 = clamp(cy + radius, 0, (int32_t)h);

    uint8_t cr = px_r(color), cg = px_g(color), cb = px_b(color);
    int32_t row, col;

    for (row = by0; row < by1; row++) {
        for (col = bx0; col < bx1; col++) {
            int32_t dx = col - cx;
            int32_t dy = row - cy;
            int32_t adx = dx < 0 ? -dx : dx;
            int32_t ady = dy < 0 ? -dy : dy;
            /* octagonal distance approximation */
            int32_t d = (adx > ady) ? (adx + ady / 2) : (ady + adx / 2);
            if (d >= radius) continue;

            int32_t falloff = (radius - d) * (int32_t)intensity / radius;
            uint32_t p = buf[row * (int32_t)w + col];
            int32_t r = (int32_t)px_r(p) + (int32_t)cr * falloff / 255;
            int32_t g = (int32_t)px_g(p) + (int32_t)cg * falloff / 255;
            int32_t b = (int32_t)px_b(p) + (int32_t)cb * falloff / 255;
            buf[row * (int32_t)w + col] = px_pack((uint8_t)clamp(r, 0, 255),
                                                   (uint8_t)clamp(g, 0, 255),
                                                   (uint8_t)clamp(b, 0, 255));
        }
    }
}

/* ---- vignette ---- */

void amni_fx_vignette(uint32_t* buf, uint32_t w, uint32_t h, uint8_t strength) {
    int32_t cx = (int32_t)w / 2;
    int32_t cy = (int32_t)h / 2;
    /* integer approximation of sqrt(w*w + h*h) / 2 using octagonal distance */
    int32_t hw = (int32_t)w / 2;
    int32_t hh = (int32_t)h / 2;
    int32_t max_dist = (hw > hh) ? (hw + hh / 2) : (hh + hw / 2);
    if (max_dist == 0) return;

    int32_t row, col;
    for (row = 0; row < (int32_t)h; row++) {
        for (col = 0; col < (int32_t)w; col++) {
            int32_t dx = col - cx;
            int32_t dy = row - cy;
            int32_t adx = dx < 0 ? -dx : dx;
            int32_t ady = dy < 0 ? -dy : dy;
            int32_t dist = (adx > ady) ? (adx + ady / 2) : (ady + adx / 2);

            int32_t darken = dist * (int32_t)strength * 2 / max_dist;
            darken = clamp(darken, 0, 255);

            uint32_t p = buf[row * (int32_t)w + col];
            int32_t r = (int32_t)px_r(p) * (255 - darken) / 255;
            int32_t g = (int32_t)px_g(p) * (255 - darken) / 255;
            int32_t b = (int32_t)px_b(p) * (255 - darken) / 255;
            buf[row * (int32_t)w + col] = px_pack((uint8_t)r, (uint8_t)g, (uint8_t)b);
        }
    }
}

/* ---- frosted glass ---- */

void amni_fx_frosted_glass(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                           int32_t x, int32_t y, int32_t rw, int32_t rh,
                           uint32_t tint_color, uint8_t tint_alpha) {
    /* step 1: heavy blur (3 passes) */
    amni_fx_blur(ctx, buf, w, h, x, y, rw, rh, 3);

    /* step 2: apply tint overlay */
    int32_t x0 = clamp(x, 0, (int32_t)w);
    int32_t y0 = clamp(y, 0, (int32_t)h);
    int32_t x1 = clamp(x + rw, 0, (int32_t)w);
    int32_t y1 = clamp(y + rh, 0, (int32_t)h);

    uint8_t tr = px_r(tint_color), tg = px_g(tint_color), tb = px_b(tint_color);
    int32_t alpha = (int32_t)tint_alpha;
    int32_t inv_alpha = 255 - alpha;

    int32_t row, col;
    for (row = y0; row < y1; row++) {
        for (col = x0; col < x1; col++) {
            uint32_t p = buf[row * (int32_t)w + col];
            int32_t r = ((int32_t)px_r(p) * inv_alpha + (int32_t)tr * alpha) / 255;
            int32_t g = ((int32_t)px_g(p) * inv_alpha + (int32_t)tg * alpha) / 255;
            int32_t b = ((int32_t)px_b(p) * inv_alpha + (int32_t)tb * alpha) / 255;
            buf[row * (int32_t)w + col] = px_pack((uint8_t)r, (uint8_t)g, (uint8_t)b);
        }
    }
}

/* ---- color grading ---- */

void amni_fx_color_grade(uint32_t* buf, uint32_t w, uint32_t h,
                         int16_t brightness, uint8_t contrast, uint8_t saturation) {
    uint32_t total = w * h;
    uint32_t i;

    for (i = 0; i < total; i++) {
        uint32_t p = buf[i];
        int32_t r = (int32_t)px_r(p);
        int32_t g = (int32_t)px_g(p);
        int32_t b = (int32_t)px_b(p);

        /* brightness */
        r = clamp(r + (int32_t)brightness, 0, 255);
        g = clamp(g + (int32_t)brightness, 0, 255);
        b = clamp(b + (int32_t)brightness, 0, 255);

        /* contrast */
        r = clamp(((r - 128) * (int32_t)contrast / 128) + 128, 0, 255);
        g = clamp(((g - 128) * (int32_t)contrast / 128) + 128, 0, 255);
        b = clamp(((b - 128) * (int32_t)contrast / 128) + 128, 0, 255);

        /* saturation */
        int32_t gray = (r + g + b) / 3;
        r = clamp(gray + ((r - gray) * (int32_t)saturation / 128), 0, 255);
        g = clamp(gray + ((g - gray) * (int32_t)saturation / 128), 0, 255);
        b = clamp(gray + ((b - gray) * (int32_t)saturation / 128), 0, 255);

        buf[i] = px_pack((uint8_t)r, (uint8_t)g, (uint8_t)b);
    }
}
