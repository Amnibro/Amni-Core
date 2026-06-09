#ifndef AMNI_CORE_GSETTINGS_H
#define AMNI_CORE_GSETTINGS_H
#include <stdint.h>
#define AMNI_GSET_MAX 32u
#define AMNI_GSET_KEY_MAX 64u
#define AMNI_GSET_STR_MAX 64u
#define AMNI_GSET_TYPE_BOOL   0u
#define AMNI_GSET_TYPE_INT    1u
#define AMNI_GSET_TYPE_STRING 2u
typedef struct{
    uint32_t in_use;
    uint32_t type;
    int64_t  ival;
    char key[AMNI_GSET_KEY_MAX];
    char sval[AMNI_GSET_STR_MAX];
}amni_gset_entry_t;
typedef struct{
    amni_gset_entry_t entries[AMNI_GSET_MAX];
    uint64_t sets;
    uint64_t gets;
    uint64_t resets;
    uint64_t rejected_bad_path;
    uint64_t rejected_type_mismatch;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_gset_ctx_t;
void amni_gset_init(amni_gset_ctx_t* ctx);
int amni_gset_set_bool(amni_gset_ctx_t* ctx, const char* key, uint32_t val);
int amni_gset_set_int(amni_gset_ctx_t* ctx, const char* key, int64_t val);
int amni_gset_set_string(amni_gset_ctx_t* ctx, const char* key, const char* val);
int amni_gset_get_bool(amni_gset_ctx_t* ctx, const char* key, uint32_t* out);
int amni_gset_get_int(amni_gset_ctx_t* ctx, const char* key, int64_t* out);
int amni_gset_get_string(amni_gset_ctx_t* ctx, const char* key, const char** out);
int amni_gset_reset(amni_gset_ctx_t* ctx, const char* key);
uint32_t amni_gset_count(const amni_gset_ctx_t* ctx);
#endif
