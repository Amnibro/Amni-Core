#ifndef AMNI_CORE_MODLOADER_H
#define AMNI_CORE_MODLOADER_H
#include <stdint.h>
#define AMNI_MOD_MAX 32u
#define AMNI_MOD_NAME_MAX 32u
#define AMNI_MOD_VERSION_MAX 16u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_MOD_NAME_MAX];
    char version[AMNI_MOD_VERSION_MAX];
    uint32_t ref_count;
    uint32_t locked;
    uint64_t size;
}amni_mod_t;
typedef struct{
    amni_mod_t mods[AMNI_MOD_MAX];
    uint32_t next_id;
    uint64_t loads;
    uint64_t unloads;
    uint64_t rejected_full;
    uint64_t rejected_dup;
    uint64_t rejected_in_use;
    uint64_t rejected_locked;
    uint64_t rejected_not_found;
}amni_mod_ctx_t;
void amni_mod_init(amni_mod_ctx_t* ctx);
uint32_t amni_mod_load(amni_mod_ctx_t* ctx, const char* name, const char* version, uint64_t size);
amni_mod_t* amni_mod_find(amni_mod_ctx_t* ctx, uint32_t id);
amni_mod_t* amni_mod_find_name(amni_mod_ctx_t* ctx, const char* name);
int amni_mod_ref(amni_mod_ctx_t* ctx, uint32_t id);
int amni_mod_unref(amni_mod_ctx_t* ctx, uint32_t id);
int amni_mod_lock(amni_mod_ctx_t* ctx, uint32_t id);
int amni_mod_unload(amni_mod_ctx_t* ctx, uint32_t id);
uint32_t amni_mod_count(const amni_mod_ctx_t* ctx);
#endif
