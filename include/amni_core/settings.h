#ifndef AMNI_CORE_SETTINGS_H
#define AMNI_CORE_SETTINGS_H
#include <stdint.h>
#define AMNI_SETTINGS_MAX 256u
#define AMNI_SETTINGS_KEY_MAX 64u
#define AMNI_SETTINGS_STR_MAX 128u
#define AMNI_SETTINGS_WATCHERS 32u
#define AMNI_SETTINGS_TYPE_BOOL  1u
#define AMNI_SETTINGS_TYPE_INT   2u
#define AMNI_SETTINGS_TYPE_UINT  3u
#define AMNI_SETTINGS_TYPE_STR   4u
#define AMNI_SETTINGS_TYPE_COLOR 5u
typedef union{
    uint32_t u;
    int32_t i;
    char s[AMNI_SETTINGS_STR_MAX];
}amni_setting_value_t;
typedef struct{
    char key[AMNI_SETTINGS_KEY_MAX];
    uint32_t in_use;
    uint32_t type;
    amni_setting_value_t value;
    uint64_t generation;
}amni_setting_t;
typedef void(*amni_setting_watch_fn)(const char* key, const amni_setting_value_t* val, void* priv);
typedef struct{
    char prefix[AMNI_SETTINGS_KEY_MAX];
    uint32_t in_use;
    amni_setting_watch_fn fn;
    void* priv;
}amni_setting_watcher_t;
typedef struct{
    amni_setting_t entries[AMNI_SETTINGS_MAX];
    amni_setting_watcher_t watchers[AMNI_SETTINGS_WATCHERS];
    uint32_t entry_count;
    uint32_t watcher_count;
    uint64_t generation_seq;
    uint64_t sets;
    uint64_t gets;
    uint64_t type_mismatches;
    uint64_t notify_calls;
}amni_settings_ctx_t;
void amni_settings_init(amni_settings_ctx_t* ctx);
int amni_settings_set_bool(amni_settings_ctx_t* ctx, const char* key, int value);
int amni_settings_set_int(amni_settings_ctx_t* ctx, const char* key, int32_t value);
int amni_settings_set_uint(amni_settings_ctx_t* ctx, const char* key, uint32_t value);
int amni_settings_set_str(amni_settings_ctx_t* ctx, const char* key, const char* value);
int amni_settings_set_color(amni_settings_ctx_t* ctx, const char* key, uint32_t argb);
int amni_settings_get_bool(amni_settings_ctx_t* ctx, const char* key, int* out);
int amni_settings_get_int(amni_settings_ctx_t* ctx, const char* key, int32_t* out);
int amni_settings_get_uint(amni_settings_ctx_t* ctx, const char* key, uint32_t* out);
int amni_settings_get_str(amni_settings_ctx_t* ctx, const char* key, char* out, uint32_t out_size);
int amni_settings_get_color(amni_settings_ctx_t* ctx, const char* key, uint32_t* out);
amni_setting_t* amni_settings_find(amni_settings_ctx_t* ctx, const char* key);
int amni_settings_watch(amni_settings_ctx_t* ctx, const char* prefix, amni_setting_watch_fn fn, void* priv);
int amni_settings_clear(amni_settings_ctx_t* ctx, const char* key);
#endif
