#ifndef AMNI_CORE_SOFTWARE_CENTER_H
#define AMNI_CORE_SOFTWARE_CENTER_H
#include <stdint.h>
#define AMNI_SWC_MAX 32u
#define AMNI_SWC_NAME_MAX 48u
#define AMNI_SWC_VERSION_MAX 16u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_SWC_NAME_MAX];
    char version[AMNI_SWC_VERSION_MAX];
}amni_swc_entry_t;
typedef struct{
    amni_swc_entry_t entries[AMNI_SWC_MAX];
    uint32_t next_id;
    uint64_t installs;
    uint64_t removes;
    uint64_t upgrades;
    uint64_t rejected_already_installed;
    uint64_t rejected_not_installed;
    uint64_t rejected_no_newer;
}amni_swc_ctx_t;
void amni_swc_init(amni_swc_ctx_t* ctx);
uint32_t amni_swc_install(amni_swc_ctx_t* ctx, const char* name, const char* version);
int amni_swc_remove(amni_swc_ctx_t* ctx, const char* name);
int amni_swc_upgrade(amni_swc_ctx_t* ctx, const char* name, const char* candidate_version);
amni_swc_entry_t* amni_swc_find(amni_swc_ctx_t* ctx, const char* name);
uint32_t amni_swc_count(const amni_swc_ctx_t* ctx);
#endif
