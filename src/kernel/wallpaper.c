#include <string.h>
#include "amni_core/wallpaper.h"

/* ---- PRNG (xorshift32) ---- */
static uint32_t wp_prng(uint32_t* state) {
    uint32_t x = *state;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    *state = x;
    return x;
}

/* ---- Clamp helper ---- */
static inline uint8_t wp_clamp8(int32_t v) {
    return (v < 0) ? 0 : (v > 255) ? 255 : (uint8_t)v;
}

/* ---- Pack BGRX pixel ---- */
static inline uint32_t wp_pack(uint8_t r, uint8_t g, uint8_t b) {
    return (uint32_t)b | ((uint32_t)g << 8) | ((uint32_t)r << 16) | 0xFF000000u;
}

/* ---- Init ---- */
void amni_wallpaper_init(amni_wallpaper_ctx_t* ctx, uint32_t w, uint32_t h, uint32_t* buffer) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->width  = w;
    ctx->height = h;
    ctx->buffer = buffer;
    ctx->mode   = AMNI_WP_AURORA;
    ctx->seed   = 0xDEADBEEFu;

    /* Build sine lookup table using quadrant-based parabolic approximation */
    for (uint32_t i = 0; i < AMNI_WP_SINE_TABLE_SZ; i++) {
        /* i: 0=0deg, 64=90deg, 128=180deg, 192=270deg */
        int32_t angle = (int32_t)(i & 127);  /* 0-127, half cycle */
        int32_t half;
        if (angle <= 64)
            half = angle * 256 / 64;           /* 0 -> 256 rising */
        else
            half = (128 - angle) * 256 / 64;   /* 256 -> 0 falling */
        /* Parabolic correction for smoother sine shape */
        half = (half * (512 - half)) / 256;
        ctx->sine_table[i] = (i < 128) ? (int16_t)half : (int16_t)(-half);
    }

    /* Generate stars */
    ctx->star_count = AMNI_WP_MAX_STARS;
    for (uint32_t s = 0; s < ctx->star_count; s++) {
        amni_wp_star_t* st = &ctx->stars[s];
        st->x = (int32_t)(wp_prng(&ctx->seed) % w);
        st->y = (int32_t)(wp_prng(&ctx->seed) % h);
        st->brightness    = (uint8_t)(100 + (wp_prng(&ctx->seed) % 156));
        st->twinkle_phase = (uint8_t)(wp_prng(&ctx->seed) & 255);
        st->twinkle_speed = (uint8_t)(1 + (wp_prng(&ctx->seed) % 4));
    }

    /* Generate matrix columns */
    for (uint32_t c = 0; c < AMNI_WP_MATRIX_COLS; c++) {
        amni_wp_matrix_col_t* mc = &ctx->matrix_cols[c];
        mc->y          = (int32_t)(wp_prng(&ctx->seed) % (h << 8));
        mc->speed      = (int32_t)(128 + (wp_prng(&ctx->seed) % 385));  /* 128-512 (8.8 fp) */
        mc->length     = (uint8_t)(5 + (wp_prng(&ctx->seed) % 21));     /* 5-25 */
        mc->char_phase = (uint8_t)(wp_prng(&ctx->seed) & 255);
        mc->brightness = (uint8_t)(160 + (wp_prng(&ctx->seed) % 96));
    }
}

/* ---- Set mode ---- */
void amni_wallpaper_set_mode(amni_wallpaper_ctx_t* ctx, amni_wp_mode_t mode) {
    if (mode >= AMNI_WP_MODE_COUNT) return;
    ctx->mode  = mode;
    ctx->frame = 0;

    /* Reinitialize matrix columns when switching to matrix mode */
    if (mode == AMNI_WP_MATRIX) {
        for (uint32_t c = 0; c < AMNI_WP_MATRIX_COLS; c++) {
            amni_wp_matrix_col_t* mc = &ctx->matrix_cols[c];
            mc->y          = -(int32_t)(wp_prng(&ctx->seed) % (ctx->height << 8));
            mc->speed      = (int32_t)(128 + (wp_prng(&ctx->seed) % 385));
            mc->length     = (uint8_t)(5 + (wp_prng(&ctx->seed) % 21));
            mc->char_phase = (uint8_t)(wp_prng(&ctx->seed) & 255);
            mc->brightness = (uint8_t)(160 + (wp_prng(&ctx->seed) % 96));
        }
    }
}

/* ---- Tick ---- */
void amni_wallpaper_tick(amni_wallpaper_ctx_t* ctx) {
    ctx->frame++;
}

/* ---- Get mode ---- */
amni_wp_mode_t amni_wallpaper_get_mode(const amni_wallpaper_ctx_t* ctx) {
    return ctx->mode;
}

/* ---- Aurora renderer ---- */
static void wp_render_aurora(amni_wallpaper_ctx_t* ctx) {
    uint32_t w = ctx->width, h = ctx->height;
    uint32_t f = ctx->frame;
    const int16_t* stab = ctx->sine_table;

    for (uint32_t y = 0; y < h; y++) {
        /* Background gradient: dark blue top to darker blue bottom */
        uint8_t bg_r = (uint8_t)(8 - (y * 6 / (h ? h : 1)));
        uint8_t bg_g = (uint8_t)(12 - (y * 8 / (h ? h : 1)));
        uint8_t bg_b = (uint8_t)(32 - (y * 16 / (h ? h : 1)));

        for (uint32_t x = 0; x < w; x++) {
            int32_t r = bg_r, g = bg_g, b = bg_b;

            /* Band 1: green/cyan */
            int32_t band1_y = stab[(x * 3 + f * 2) & 255] / 4 + (int32_t)(h / 3);
            int32_t dy1 = (int32_t)y - band1_y;
            if (dy1 < 0) dy1 = -dy1;
            if (dy1 < 40) {
                int32_t intensity = (40 - dy1) * 255 / 40;
                g += intensity;
                b += intensity / 2;
            }

            /* Band 2: blue/purple */
            int32_t band2_y = stab[(x * 2 + f * 3 + 80) & 255] / 3 + (int32_t)(h / 2);
            int32_t dy2 = (int32_t)y - band2_y;
            if (dy2 < 0) dy2 = -dy2;
            if (dy2 < 35) {
                int32_t intensity = (35 - dy2) * 255 / 35;
                r += intensity / 3;
                b += intensity;
            }

            /* Band 3: green */
            int32_t band3_y = stab[(x * 4 + f + 160) & 255] / 5 + (int32_t)(h * 2 / 5);
            int32_t dy3 = (int32_t)y - band3_y;
            if (dy3 < 0) dy3 = -dy3;
            if (dy3 < 30) {
                int32_t intensity = (30 - dy3) * 255 / 30;
                g += intensity * 2 / 3;
                b += intensity / 4;
            }

            ctx->buffer[y * w + x] = wp_pack(wp_clamp8(r), wp_clamp8(g), wp_clamp8(b));
        }
    }

    /* Twinkling stars overlay */
    for (uint32_t s = 0; s < ctx->star_count; s++) {
        const amni_wp_star_t* st = &ctx->stars[s];
        if ((uint32_t)st->x >= w || (uint32_t)st->y >= h) continue;
        int32_t twinkle = stab[(st->twinkle_phase + f * st->twinkle_speed) & 255];
        int32_t bright = st->brightness + twinkle / 4;
        if (bright < 0) bright = 0;
        if (bright > 255) bright = 255;
        uint32_t idx = (uint32_t)st->y * w + (uint32_t)st->x;
        uint32_t existing = ctx->buffer[idx];
        int32_t er = (int32_t)((existing >> 16) & 0xFF) + bright;
        int32_t eg = (int32_t)((existing >> 8) & 0xFF) + bright;
        int32_t eb = (int32_t)(existing & 0xFF) + bright;
        ctx->buffer[idx] = wp_pack(wp_clamp8(er), wp_clamp8(eg), wp_clamp8(eb));
    }
}

/* ---- Nebula renderer ---- */
static void wp_render_nebula(amni_wallpaper_ctx_t* ctx) {
    uint32_t w = ctx->width, h = ctx->height;
    uint32_t f = ctx->frame;
    const int16_t* stab = ctx->sine_table;

    /* Drifting nebula glow centers */
    int32_t cx1 = (int32_t)(w * 3 / 4) + stab[f & 255] * (int32_t)w / (256 * 8);
    int32_t cy1 = (int32_t)(h / 3) + stab[(f * 2 + 64) & 255] * (int32_t)h / (256 * 12);
    int32_t cx2 = (int32_t)(w / 4) + stab[(f + 128) & 255] * (int32_t)w / (256 * 6);
    int32_t cy2 = (int32_t)(h * 2 / 3) + stab[(f * 3 + 32) & 255] * (int32_t)h / (256 * 10);

    for (uint32_t y = 0; y < h; y++) {
        /* Dark gradient background */
        uint8_t bg_r = (uint8_t)(6 - (y * 4 / (h ? h : 1)));
        uint8_t bg_g = (uint8_t)(4 - (y * 3 / (h ? h : 1)));
        uint8_t bg_b = (uint8_t)(20 - (y * 10 / (h ? h : 1)));

        for (uint32_t x = 0; x < w; x++) {
            int32_t r = bg_r, g = bg_g, b = bg_b;

            /* Nebula glow 1: purple/magenta */
            int32_t dx1 = (int32_t)x - cx1;
            int32_t dy1 = (int32_t)y - cy1;
            int32_t dist1 = (dx1 * dx1 + dy1 * dy1) / 256;
            if (dist1 < 800) {
                int32_t glow = (800 - dist1) * 255 / 800;
                r += glow * 3 / 4;
                g += glow / 6;
                b += glow;
            }

            /* Nebula glow 2: blue/cyan */
            int32_t dx2 = (int32_t)x - cx2;
            int32_t dy2 = (int32_t)y - cy2;
            int32_t dist2 = (dx2 * dx2 + dy2 * dy2) / 256;
            if (dist2 < 600) {
                int32_t glow = (600 - dist2) * 255 / 600;
                r += glow / 5;
                g += glow / 2;
                b += glow * 4 / 5;
            }

            ctx->buffer[y * w + x] = wp_pack(wp_clamp8(r), wp_clamp8(g), wp_clamp8(b));
        }
    }

    /* Twinkling stars overlay */
    for (uint32_t s = 0; s < ctx->star_count; s++) {
        const amni_wp_star_t* st = &ctx->stars[s];
        if ((uint32_t)st->x >= w || (uint32_t)st->y >= h) continue;
        int32_t twinkle = stab[(st->twinkle_phase + f * st->twinkle_speed) & 255];
        int32_t bright = st->brightness + twinkle / 3;
        if (bright < 0) bright = 0;
        if (bright > 255) bright = 255;
        uint32_t idx = (uint32_t)st->y * w + (uint32_t)st->x;
        uint32_t existing = ctx->buffer[idx];
        int32_t er = (int32_t)((existing >> 16) & 0xFF) + bright;
        int32_t eg = (int32_t)((existing >> 8) & 0xFF) + bright;
        int32_t eb = (int32_t)(existing & 0xFF) + bright;
        ctx->buffer[idx] = wp_pack(wp_clamp8(er), wp_clamp8(eg), wp_clamp8(eb));
    }
}

/* ---- Matrix renderer ---- */
static void wp_render_matrix(amni_wallpaper_ctx_t* ctx) {
    uint32_t w = ctx->width, h = ctx->height;
    uint32_t col_width = (w > 0) ? (w / AMNI_WP_MATRIX_COLS) : 1;
    if (col_width < 1) col_width = 1;
    uint32_t block_h = col_width;  /* square blocks */

    /* Clear to black */
    memset(ctx->buffer, 0, w * h * sizeof(uint32_t));

    for (uint32_t c = 0; c < AMNI_WP_MATRIX_COLS; c++) {
        amni_wp_matrix_col_t* mc = &ctx->matrix_cols[c];

        /* Advance position */
        mc->y += mc->speed;
        mc->char_phase++;

        /* Head position in pixels */
        int32_t head_py = mc->y >> 8;

        /* Reset if fallen past bottom */
        if (head_py > (int32_t)(h + mc->length * block_h)) {
            mc->y = -(int32_t)(wp_prng(&ctx->seed) % (h << 8));
            mc->speed = (int32_t)(128 + (wp_prng(&ctx->seed) % 385));
            mc->length = (uint8_t)(5 + (wp_prng(&ctx->seed) % 21));
            mc->brightness = (uint8_t)(160 + (wp_prng(&ctx->seed) % 96));
            mc->char_phase = (uint8_t)(wp_prng(&ctx->seed) & 255);
            continue;
        }

        uint32_t col_x = c * col_width;

        /* Draw trail from head going upward */
        for (uint32_t t = 0; t < mc->length; t++) {
            int32_t block_y = head_py - (int32_t)(t * block_h);
            if (block_y < 0 || (uint32_t)block_y >= h) continue;

            /* Brightness fades along trail */
            int32_t trail_bright;
            if (t == 0)
                trail_bright = mc->brightness;  /* head is brightest */
            else
                trail_bright = mc->brightness * (int32_t)(mc->length - t) / (int32_t)mc->length;

            uint8_t g_val = wp_clamp8(trail_bright);
            uint8_t r_val = (t == 0) ? (uint8_t)(g_val / 2) : 0;  /* head has slight white tint */
            uint8_t b_val = (t == 0) ? (uint8_t)(g_val / 4) : 0;

            /* Fill 8x8 block with pseudo-random pattern for character look */
            uint32_t pattern_seed = (mc->char_phase + t) * 7 + c * 13;
            for (uint32_t by = 0; by < block_h && (uint32_t)block_y + by < h; by++) {
                for (uint32_t bx = 0; bx < col_width && col_x + bx < w; bx++) {
                    /* Simple hash for random fill pattern */
                    uint32_t hash = (pattern_seed + by * 5 + bx * 3) ^ (pattern_seed >> 3);
                    if (hash & 1) {
                        uint32_t px = col_x + bx;
                        uint32_t py = (uint32_t)block_y + by;
                        ctx->buffer[py * w + px] = wp_pack(r_val, g_val, b_val);
                    }
                }
            }
        }
    }
}

/* ---- Gradient flow renderer ---- */
static void wp_render_gradient_flow(amni_wallpaper_ctx_t* ctx) {
    uint32_t w = ctx->width, h = ctx->height;
    uint32_t f = ctx->frame;

    for (uint32_t y = 0; y < h; y++) {
        for (uint32_t x = 0; x < w; x++) {
            /* Hue cycles 0-1535 (6 sectors of 256 each) */
            int32_t hue = (int32_t)((x + y / 2 + f * 2) % 1536);
            if (hue < 0) hue += 1536;

            int32_t sector = hue / 256;
            int32_t frac   = hue % 256;

            /* Saturation=200, Value varies for depth */
            int32_t val = 100 + (int32_t)(y * 80 / (h ? h : 1));
            int32_t sat = 200;

            /* HSV to RGB with integer math */
            int32_t c_val = val * sat / 255;           /* chroma */
            int32_t x_val = c_val * (256 - ((frac < 128) ? (256 - frac * 2) : (frac * 2 - 256))) / 256;
            int32_t m     = val - c_val;

            int32_t r, g, b;
            switch (sector) {
            case 0: r = c_val; g = x_val; b = 0;     break;  /* red->yellow */
            case 1: r = x_val; g = c_val; b = 0;     break;  /* yellow->green */
            case 2: r = 0;     g = c_val; b = x_val; break;  /* green->cyan */
            case 3: r = 0;     g = x_val; b = c_val; break;  /* cyan->blue */
            case 4: r = x_val; g = 0;     b = c_val; break;  /* blue->magenta */
            default:r = c_val; g = 0;     b = x_val; break;  /* magenta->red */
            }

            r += m; g += m; b += m;

            ctx->buffer[y * w + x] = wp_pack(wp_clamp8(r), wp_clamp8(g), wp_clamp8(b));
        }
    }
}

/* ---- Main render dispatch ---- */
void amni_wallpaper_render(amni_wallpaper_ctx_t* ctx) {
    if (!ctx->buffer) return;

    switch (ctx->mode) {
    case AMNI_WP_AURORA:        wp_render_aurora(ctx);        break;
    case AMNI_WP_NEBULA:        wp_render_nebula(ctx);        break;
    case AMNI_WP_MATRIX:        wp_render_matrix(ctx);        break;
    case AMNI_WP_GRADIENT_FLOW: wp_render_gradient_flow(ctx); break;
    default: break;
    }
}
