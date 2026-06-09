#ifndef AMNI_CORE_ICON_THEME_H
#define AMNI_CORE_ICON_THEME_H
#include <stdint.h>
#define AMNI_ICON_THEME_MAX 8u
#define AMNI_ICON_MAX 64u
#define AMNI_ICON_NAME_MAX 48u
#define AMNI_ICON_PATH_MAX 96u
typedef struct{
    uint32_t in_use;
    char name[AMNI_ICON_NAME_MAX];
    char path[AMNI_ICON_PATH_MAX];
    uint32_t size;
}amni_icon_entry_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_ICON_NAME_MAX];
    uint32_t is_fallback;
    amni_icon_entry_t icons[AMNI_ICON_MAX];
}amni_icon_theme_t;
typedef struct{
    amni_icon_theme_t themes[AMNI_ICON_THEME_MAX];
    uint32_t next_id;
    uint32_t active_theme_id;
    uint32_t fallback_theme_id;
    uint64_t lookups;
    uint64_t hits_active;
    uint64_t hits_fallback;
    uint64_t misses;
}amni_icon_ctx_t;
void amni_icon_init(amni_icon_ctx_t* ctx);
uint32_t amni_icon_theme_register(amni_icon_ctx_t* ctx, const char* name, int is_fallback);
int amni_icon_set_active(amni_icon_ctx_t* ctx, uint32_t theme_id);
int amni_icon_add(amni_icon_ctx_t* ctx, uint32_t theme_id, const char* name, uint32_t size, const char* path);
const amni_icon_entry_t* amni_icon_lookup(amni_icon_ctx_t* ctx, const char* name, uint32_t size);
#endif
