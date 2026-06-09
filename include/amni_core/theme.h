#ifndef AMNI_CORE_THEME_H
#define AMNI_CORE_THEME_H
#include <stdint.h>
#define AMNI_THEME_MAX 16u
#define AMNI_THEME_NAME_MAX 32u
#define AMNI_THEME_TOKEN_BG       0u
#define AMNI_THEME_TOKEN_FG       1u
#define AMNI_THEME_TOKEN_ACCENT   2u
#define AMNI_THEME_TOKEN_SURFACE  3u
#define AMNI_THEME_TOKEN_BORDER   4u
#define AMNI_THEME_TOKEN_MUTED    5u
#define AMNI_THEME_TOKEN_ERROR    6u
#define AMNI_THEME_TOKEN_WARN     7u
#define AMNI_THEME_TOKEN_OK       8u
#define AMNI_THEME_TOKEN_LINK     9u
#define AMNI_THEME_TOKEN_COUNT    10u
typedef uint32_t amni_color_t;
#define AMNI_RGBA(r,g,b,a) (((amni_color_t)(a)<<24)|((amni_color_t)(r)<<16)|((amni_color_t)(g)<<8)|(amni_color_t)(b))
#define AMNI_RGB(r,g,b) AMNI_RGBA(r,g,b,0xFFu)
typedef struct{
    char name[AMNI_THEME_NAME_MAX];
    uint32_t in_use;
    uint32_t dark;
    amni_color_t tokens[AMNI_THEME_TOKEN_COUNT];
}amni_theme_pkg_t;
typedef struct{
    amni_theme_pkg_t themes[AMNI_THEME_MAX];
    uint32_t theme_count;
    uint32_t active_index;
    uint64_t switches;
}amni_theme_ctx_t;
void amni_theme_ctx_init(amni_theme_ctx_t* ctx);
int amni_theme_register(amni_theme_ctx_t* ctx, const amni_theme_pkg_t* theme);
int amni_theme_set_active(amni_theme_ctx_t* ctx, const char* name);
const amni_theme_pkg_t* amni_theme_active(const amni_theme_ctx_t* ctx);
const amni_theme_pkg_t* amni_theme_find(const amni_theme_ctx_t* ctx, const char* name);
amni_color_t amni_theme_color(const amni_theme_ctx_t* ctx, uint32_t token);
void amni_theme_install_defaults(amni_theme_ctx_t* ctx);
#endif
