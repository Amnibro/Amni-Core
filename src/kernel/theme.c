#include <string.h>
#include "amni_core/theme.h"
static int sceq(const char* a, const char* b){
    uint32_t i=0u;
    for(;a[i]&&b[i]&&a[i]==b[i];i++);
    return a[i]==b[i];
}
static void copy_name(char* dst, const char* src){
    uint32_t i=0u;
    if(!src){dst[0]='\0';return;}
    for(;i<AMNI_THEME_NAME_MAX-1u&&src[i];i++)dst[i]=src[i];
    dst[i]='\0';
}
void amni_theme_ctx_init(amni_theme_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
}
int amni_theme_register(amni_theme_ctx_t* ctx, const amni_theme_pkg_t* theme){
    if(!ctx||!theme||!theme->name[0]||ctx->theme_count>=AMNI_THEME_MAX)return 0;
    for(uint32_t i=0;i<ctx->theme_count;i++)if(sceq(ctx->themes[i].name,theme->name))return 0;
    memcpy(&ctx->themes[ctx->theme_count],theme,sizeof(*theme));
    ctx->themes[ctx->theme_count].in_use=1u;
    ctx->theme_count++;
    return 1;
}
int amni_theme_set_active(amni_theme_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<ctx->theme_count;i++)if(sceq(ctx->themes[i].name,name)){ctx->active_index=i;ctx->switches++;return 1;}
    return 0;
}
const amni_theme_pkg_t* amni_theme_active(const amni_theme_ctx_t* ctx){
    return (ctx&&ctx->theme_count>0u&&ctx->active_index<ctx->theme_count)?&ctx->themes[ctx->active_index]:0;
}
const amni_theme_pkg_t* amni_theme_find(const amni_theme_ctx_t* ctx, const char* name){
    if(!ctx||!name)return 0;
    for(uint32_t i=0;i<ctx->theme_count;i++)if(sceq(ctx->themes[i].name,name))return &ctx->themes[i];
    return 0;
}
amni_color_t amni_theme_color(const amni_theme_ctx_t* ctx, uint32_t token){
    const amni_theme_pkg_t* t=amni_theme_active(ctx);
    if(!t||token>=AMNI_THEME_TOKEN_COUNT)return 0u;
    return t->tokens[token];
}
void amni_theme_install_defaults(amni_theme_ctx_t* ctx){
    if(!ctx)return;
    amni_theme_pkg_t t;
    memset(&t,0,sizeof(t));
    copy_name(t.name,"Light");
    t.dark=0u;
    t.tokens[AMNI_THEME_TOKEN_BG]=AMNI_RGB(0xFA,0xFA,0xFC);
    t.tokens[AMNI_THEME_TOKEN_FG]=AMNI_RGB(0x1A,0x1B,0x1F);
    t.tokens[AMNI_THEME_TOKEN_ACCENT]=AMNI_RGB(0x32,0x6B,0xE6);
    t.tokens[AMNI_THEME_TOKEN_SURFACE]=AMNI_RGB(0xFF,0xFF,0xFF);
    t.tokens[AMNI_THEME_TOKEN_BORDER]=AMNI_RGB(0xD0,0xD2,0xD7);
    t.tokens[AMNI_THEME_TOKEN_MUTED]=AMNI_RGB(0x70,0x74,0x80);
    t.tokens[AMNI_THEME_TOKEN_ERROR]=AMNI_RGB(0xD0,0x33,0x36);
    t.tokens[AMNI_THEME_TOKEN_WARN]=AMNI_RGB(0xE6,0xA3,0x1A);
    t.tokens[AMNI_THEME_TOKEN_OK]=AMNI_RGB(0x2E,0xA0,0x4F);
    t.tokens[AMNI_THEME_TOKEN_LINK]=AMNI_RGB(0x21,0x57,0xC4);
    amni_theme_register(ctx,&t);
    memset(&t,0,sizeof(t));
    copy_name(t.name,"Dark");
    t.dark=1u;
    t.tokens[AMNI_THEME_TOKEN_BG]=AMNI_RGB(0x14,0x16,0x1A);
    t.tokens[AMNI_THEME_TOKEN_FG]=AMNI_RGB(0xEC,0xEE,0xF2);
    t.tokens[AMNI_THEME_TOKEN_ACCENT]=AMNI_RGB(0x6E,0xA2,0xFF);
    t.tokens[AMNI_THEME_TOKEN_SURFACE]=AMNI_RGB(0x1E,0x21,0x27);
    t.tokens[AMNI_THEME_TOKEN_BORDER]=AMNI_RGB(0x32,0x37,0x3F);
    t.tokens[AMNI_THEME_TOKEN_MUTED]=AMNI_RGB(0x96,0x9C,0xA8);
    t.tokens[AMNI_THEME_TOKEN_ERROR]=AMNI_RGB(0xFF,0x6B,0x6E);
    t.tokens[AMNI_THEME_TOKEN_WARN]=AMNI_RGB(0xFF,0xC4,0x57);
    t.tokens[AMNI_THEME_TOKEN_OK]=AMNI_RGB(0x6E,0xD9,0x8E);
    t.tokens[AMNI_THEME_TOKEN_LINK]=AMNI_RGB(0x8C,0xB6,0xFF);
    amni_theme_register(ctx,&t);
    memset(&t,0,sizeof(t));
    copy_name(t.name,"Amni");
    t.dark=1u;
    t.tokens[AMNI_THEME_TOKEN_BG]=AMNI_RGB(0x0A,0x0C,0x12);
    t.tokens[AMNI_THEME_TOKEN_FG]=AMNI_RGB(0xE6,0xF0,0xFA);
    t.tokens[AMNI_THEME_TOKEN_ACCENT]=AMNI_RGB(0x00,0xE5,0xC3);
    t.tokens[AMNI_THEME_TOKEN_SURFACE]=AMNI_RGB(0x12,0x18,0x22);
    t.tokens[AMNI_THEME_TOKEN_BORDER]=AMNI_RGB(0x1E,0x2A,0x3A);
    t.tokens[AMNI_THEME_TOKEN_MUTED]=AMNI_RGB(0x7E,0x8E,0xA2);
    t.tokens[AMNI_THEME_TOKEN_ERROR]=AMNI_RGB(0xFF,0x4F,0x5E);
    t.tokens[AMNI_THEME_TOKEN_WARN]=AMNI_RGB(0xFF,0xB7,0x3D);
    t.tokens[AMNI_THEME_TOKEN_OK]=AMNI_RGB(0x4D,0xE6,0x91);
    t.tokens[AMNI_THEME_TOKEN_LINK]=AMNI_RGB(0x6E,0xC8,0xFF);
    amni_theme_register(ctx,&t);
}
