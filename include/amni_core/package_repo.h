#ifndef AMNI_CORE_PACKAGE_REPO_H
#define AMNI_CORE_PACKAGE_REPO_H
#include <stdint.h>
#define AMNI_PKGREPO_MAX 64u
#define AMNI_PKGREPO_NAME_MAX 48u
#define AMNI_PKGREPO_VERSION_MAX 16u
#define AMNI_PKGREPO_DESC_MAX 96u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_PKGREPO_NAME_MAX];
    char version[AMNI_PKGREPO_VERSION_MAX];
    char desc[AMNI_PKGREPO_DESC_MAX];
    uint32_t size_kb;
}amni_pkgrepo_entry_t;
typedef struct{
    amni_pkgrepo_entry_t entries[AMNI_PKGREPO_MAX];
    uint32_t next_id;
    uint64_t adds;
    uint64_t removes;
    uint64_t rejected_dup;
    uint64_t searches;
}amni_pkgrepo_ctx_t;
void amni_pkgrepo_init(amni_pkgrepo_ctx_t* ctx);
uint32_t amni_pkgrepo_add(amni_pkgrepo_ctx_t* ctx, const char* name, const char* version, const char* desc, uint32_t size_kb);
amni_pkgrepo_entry_t* amni_pkgrepo_find(amni_pkgrepo_ctx_t* ctx, const char* name, const char* version);
amni_pkgrepo_entry_t* amni_pkgrepo_find_latest(amni_pkgrepo_ctx_t* ctx, const char* name);
uint32_t amni_pkgrepo_search(amni_pkgrepo_ctx_t* ctx, const char* query, amni_pkgrepo_entry_t** out, uint32_t cap);
int amni_pkgrepo_remove(amni_pkgrepo_ctx_t* ctx, uint32_t id);
uint32_t amni_pkgrepo_count(const amni_pkgrepo_ctx_t* ctx);
#endif
