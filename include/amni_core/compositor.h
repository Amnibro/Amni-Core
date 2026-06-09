#ifndef AMNI_CORE_COMPOSITOR_H
#define AMNI_CORE_COMPOSITOR_H
#include <stdint.h>

#define AMNI_COMP_MAX_LAYERS 8u

typedef enum {
    AMNI_LAYER_NONE = 0,
    AMNI_LAYER_NORMAL,      /* simple alpha blend */
    AMNI_LAYER_ADDITIVE,    /* additive blend (glow/particles) */
    AMNI_LAYER_MULTIPLY      /* multiply blend (shadows/vignette) */
} amni_blend_mode_t;

typedef struct {
    uint32_t* buffer;       /* pixel data for this layer */
    uint32_t  w, h;
    int32_t   x, y;         /* offset in output */
    uint8_t   alpha;        /* layer opacity 0-255 */
    uint8_t   visible;
    uint8_t   blur_radius;  /* 0=none, 1-5 box blur passes */
    uint8_t   glow_enabled;
    uint32_t  glow_color;
    uint8_t   glow_intensity;
    amni_blend_mode_t blend;
    uint8_t   z_order;      /* lower = further back */
} amni_comp_layer_t;

typedef struct {
    amni_comp_layer_t layers[AMNI_COMP_MAX_LAYERS];
    uint32_t layer_count;
    uint32_t* output;       /* final composited output buffer */
    uint32_t  out_w, out_h;
    uint32_t* scratch;      /* temp buffer for blur ops */
    uint32_t  scratch_sz;   /* in pixels */
    uint32_t  frame_count;
    uint32_t  composite_calls;
} amni_comp_ctx_t;

void amni_comp_init(amni_comp_ctx_t* ctx, uint32_t* output, uint32_t w, uint32_t h);
void amni_comp_set_scratch(amni_comp_ctx_t* ctx, uint32_t* buf, uint32_t sz);

/* Layer management */
int amni_comp_layer_add(amni_comp_ctx_t* ctx, uint32_t* buf, uint32_t w, uint32_t h,
                        int32_t x, int32_t y, uint8_t alpha, amni_blend_mode_t blend);
int amni_comp_layer_remove(amni_comp_ctx_t* ctx, uint32_t idx);
int amni_comp_layer_set_alpha(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t alpha);
int amni_comp_layer_set_visible(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t visible);
int amni_comp_layer_set_blur(amni_comp_ctx_t* ctx, uint32_t idx, uint8_t passes);
int amni_comp_layer_set_glow(amni_comp_ctx_t* ctx, uint32_t idx,
                              uint32_t color, uint8_t intensity);
int amni_comp_layer_set_pos(amni_comp_ctx_t* ctx, uint32_t idx, int32_t x, int32_t y);

/* Compositing */
void amni_comp_composite(amni_comp_ctx_t* ctx);

/* Query */
uint32_t amni_comp_layer_count(const amni_comp_ctx_t* ctx);

#endif
