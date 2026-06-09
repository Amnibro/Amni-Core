#ifndef AMNI_CORE_EFFECTS_H
#define AMNI_CORE_EFFECTS_H
#include <stdint.h>

#define AMNI_FX_MAX_BLUR_RADIUS 5u
#define AMNI_FX_BLOOM_THRESHOLD 180u

typedef struct {
    uint8_t blur_passes;      /* number of box blur passes (1-3) */
    uint8_t bloom_enabled;
    uint8_t vignette_enabled;
    uint8_t vignette_strength; /* 0-255 */
    int16_t brightness;        /* -128 to 127 */
    uint8_t contrast;          /* 0-255, 128=normal */
    uint8_t saturation;        /* 0-255, 128=normal */
} amni_fx_config_t;

typedef struct {
    amni_fx_config_t config;
    uint32_t* temp_buf;       /* scratch buffer for multi-pass operations */
    uint32_t temp_w;
    uint32_t temp_h;
    uint32_t blur_calls;
    uint32_t bloom_calls;
    uint32_t vignette_calls;
} amni_fx_ctx_t;

void amni_fx_init(amni_fx_ctx_t* ctx);
void amni_fx_set_temp(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h);

/* Effects that operate on pixel buffers */
void amni_fx_blur(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                  int32_t x, int32_t y, int32_t rw, int32_t rh, uint8_t passes);
void amni_fx_bloom(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                   uint8_t threshold, uint8_t intensity);
void amni_fx_glow(uint32_t* buf, uint32_t w, uint32_t h,
                  int32_t cx, int32_t cy, int32_t radius, uint32_t color, uint8_t intensity);
void amni_fx_vignette(uint32_t* buf, uint32_t w, uint32_t h, uint8_t strength);
void amni_fx_frosted_glass(amni_fx_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                           int32_t x, int32_t y, int32_t rw, int32_t rh,
                           uint32_t tint_color, uint8_t tint_alpha);
void amni_fx_color_grade(uint32_t* buf, uint32_t w, uint32_t h,
                         int16_t brightness, uint8_t contrast, uint8_t saturation);

#endif
