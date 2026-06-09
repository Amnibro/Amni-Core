#include <string.h>
#include "amni_core/xrandr.h"
static int amni_xrandr_streq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&b[i]&&a[i]==b[i])i++;
    return a[i]==0&&b[i]==0;
}
static void amni_xrandr_strcpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_xrandr_init(amni_xrandr_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
static amni_xrandr_output_t* amni_xrandr_find(amni_xrandr_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<AMNI_XRANDR_OUTPUT_MAX;i++)if(ctx->outputs[i].in_use&&amni_xrandr_streq(ctx->outputs[i].name,name))return &ctx->outputs[i];
    return 0;
}
int amni_xrandr_register(amni_xrandr_ctx_t* ctx, const char* name, uint32_t connected){
    if(!ctx||!name||!name[0])return 0;
    if(amni_xrandr_find(ctx,name)){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_XRANDR_OUTPUT_MAX;i++){
        if(!ctx->outputs[i].in_use){
            amni_xrandr_output_t* o=&ctx->outputs[i];
            memset(o,0,sizeof(*o));
            o->in_use=1u;o->connected=connected?1u:0u;o->rotation=AMNI_XRANDR_ROT_NORMAL;
            amni_xrandr_strcpy(o->name,name,AMNI_XRANDR_NAME_MAX);
            ctx->registers++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
static int amni_xrandr_find_mode_idx(amni_xrandr_output_t* o, uint32_t w, uint32_t h, uint32_t r){
    for(uint32_t i=0;i<AMNI_XRANDR_MODE_MAX;i++)if(o->modes[i].in_use&&o->modes[i].width==w&&o->modes[i].height==h&&o->modes[i].refresh_hz==r)return (int)i;
    return -1;
}
int amni_xrandr_add_mode(amni_xrandr_ctx_t* ctx, const char* name, uint32_t width, uint32_t height, uint32_t refresh_hz){
    amni_xrandr_output_t* o=amni_xrandr_find(ctx,name);
    if(!o){if(ctx)ctx->rejected_unknown++;return 0;}
    if(amni_xrandr_find_mode_idx(o,width,height,refresh_hz)>=0){ctx->rejected_dup++;return 0;}
    for(uint32_t i=0;i<AMNI_XRANDR_MODE_MAX;i++){
        if(!o->modes[i].in_use){
            o->modes[i].in_use=1u;o->modes[i].width=width;o->modes[i].height=height;o->modes[i].refresh_hz=refresh_hz;
            ctx->mode_adds++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_xrandr_set_mode(amni_xrandr_ctx_t* ctx, const char* name, uint32_t width, uint32_t height, uint32_t refresh_hz){
    amni_xrandr_output_t* o=amni_xrandr_find(ctx,name);
    if(!o){if(ctx)ctx->rejected_unknown++;return 0;}
    int m=amni_xrandr_find_mode_idx(o,width,height,refresh_hz);
    if(m<0){ctx->rejected_bad_mode++;return 0;}
    o->active_mode=(uint32_t)m;o->has_active=1u;ctx->mode_sets++;
    return 1;
}
int amni_xrandr_set_rotation(amni_xrandr_ctx_t* ctx, const char* name, uint32_t rotation){
    amni_xrandr_output_t* o=amni_xrandr_find(ctx,name);
    if(!o){if(ctx)ctx->rejected_unknown++;return 0;}
    if(rotation>AMNI_XRANDR_ROT_RIGHT){ctx->rejected_bad_rotation++;return 0;}
    o->rotation=rotation;ctx->rotations++;return 1;
}
int amni_xrandr_set_position(amni_xrandr_ctx_t* ctx, const char* name, int32_t x, int32_t y){
    amni_xrandr_output_t* o=amni_xrandr_find(ctx,name);
    if(!o){if(ctx)ctx->rejected_unknown++;return 0;}
    o->x=x;o->y=y;ctx->positions++;return 1;
}
uint32_t amni_xrandr_output_count(const amni_xrandr_ctx_t* ctx){
    if(!ctx)return 0u;uint32_t n=0u;
    for(uint32_t i=0;i<AMNI_XRANDR_OUTPUT_MAX;i++)if(ctx->outputs[i].in_use)n++;
    return n;
}
