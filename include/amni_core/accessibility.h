#ifndef AMNI_CORE_ACCESSIBILITY_H
#define AMNI_CORE_ACCESSIBILITY_H
#include <stdint.h>
#define AMNI_A11Y_FEATURES_MAX 8u
typedef enum{
    AMNI_A11Y_SCREEN_READER=0,
    AMNI_A11Y_MAGNIFIER=1,
    AMNI_A11Y_HIGH_CONTRAST=2,
    AMNI_A11Y_LARGE_TEXT=3,
    AMNI_A11Y_STICKY_KEYS=4,
    AMNI_A11Y_SLOW_KEYS=5,
    AMNI_A11Y_BOUNCE_KEYS=6,
    AMNI_A11Y_VISUAL_BELL=7
}amni_a11y_feature_t;
typedef struct{
    uint32_t enabled[AMNI_A11Y_FEATURES_MAX];
    uint32_t zoom_pct;
    uint32_t text_scale_pct;
    uint64_t toggles;
    uint64_t rejected_unknown;
    uint64_t rejected_zoom_range;
}amni_a11y_ctx_t;
void amni_a11y_init(amni_a11y_ctx_t* ctx);
int amni_a11y_toggle(amni_a11y_ctx_t* ctx, amni_a11y_feature_t feature, int enabled);
int amni_a11y_is_enabled(const amni_a11y_ctx_t* ctx, amni_a11y_feature_t feature);
int amni_a11y_set_zoom(amni_a11y_ctx_t* ctx, uint32_t zoom_pct);
int amni_a11y_set_text_scale(amni_a11y_ctx_t* ctx, uint32_t pct);
#endif
