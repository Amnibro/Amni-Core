#include <string.h>
#include "amni_core/accessibility.h"
void amni_a11y_init(amni_a11y_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->zoom_pct=100u;
    ctx->text_scale_pct=100u;
}
int amni_a11y_toggle(amni_a11y_ctx_t* ctx, amni_a11y_feature_t feature, int enabled){
    if(!ctx)return 0;
    if((uint32_t)feature>=AMNI_A11Y_FEATURES_MAX){ctx->rejected_unknown++;return 0;}
    ctx->enabled[feature]=enabled?1u:0u;
    ctx->toggles++;
    return 1;
}
int amni_a11y_is_enabled(const amni_a11y_ctx_t* ctx, amni_a11y_feature_t feature){
    if(!ctx||(uint32_t)feature>=AMNI_A11Y_FEATURES_MAX)return 0;
    return ctx->enabled[feature]?1:0;
}
int amni_a11y_set_zoom(amni_a11y_ctx_t* ctx, uint32_t zoom_pct){
    if(!ctx)return 0;
    if(zoom_pct<100u||zoom_pct>800u){ctx->rejected_zoom_range++;return 0;}
    ctx->zoom_pct=zoom_pct;
    return 1;
}
int amni_a11y_set_text_scale(amni_a11y_ctx_t* ctx, uint32_t pct){
    if(!ctx)return 0;
    if(pct<50u||pct>400u){ctx->rejected_zoom_range++;return 0;}
    ctx->text_scale_pct=pct;
    return 1;
}
