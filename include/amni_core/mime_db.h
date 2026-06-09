#ifndef AMNI_CORE_MIME_DB_H
#define AMNI_CORE_MIME_DB_H
#include <stdint.h>
#define AMNI_MIMEDB_MAX 64u
#define AMNI_MIMEDB_EXT_MAX 8u
#define AMNI_MIMEDB_TYPE_MAX 48u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char ext[AMNI_MIMEDB_EXT_MAX];
    char mime[AMNI_MIMEDB_TYPE_MAX];
    uint32_t default_app;
}amni_mimedb_entry_t;
typedef struct{
    amni_mimedb_entry_t entries[AMNI_MIMEDB_MAX];
    uint32_t next_id;
    uint64_t lookups;
    uint64_t lookups_miss;
    uint64_t rejected_full;
    uint64_t rejected_unknown_mime;
}amni_mimedb_ctx_t;
void amni_mimedb_init(amni_mimedb_ctx_t* ctx);
uint32_t amni_mimedb_register(amni_mimedb_ctx_t* ctx, const char* ext, const char* mime);
amni_mimedb_entry_t* amni_mimedb_lookup_ext(amni_mimedb_ctx_t* ctx, const char* ext);
amni_mimedb_entry_t* amni_mimedb_lookup_mime(amni_mimedb_ctx_t* ctx, const char* mime);
int amni_mimedb_set_default_app(amni_mimedb_ctx_t* ctx, const char* mime, uint32_t app_id);
uint32_t amni_mimedb_default_app_for_path(amni_mimedb_ctx_t* ctx, const char* path);
#endif
