#ifndef AMNI_CORE_RSYNC_GUARDIAN_H
#define AMNI_CORE_RSYNC_GUARDIAN_H
#include <stdint.h>
#define AMNI_RSYNCD_MAX 8
#define AMNI_RSYNCD_NAME_MAX 24
#define AMNI_RSYNCD_PATH_MAX 48
#define AMNI_RSYNCD_USERS_MAX 48
typedef struct{
    uint32_t in_use;
    char name[AMNI_RSYNCD_NAME_MAX];
    char path[AMNI_RSYNCD_PATH_MAX];
    char auth_users[AMNI_RSYNCD_USERS_MAX];
    uint32_t read_only;
    uint64_t pulls;
    uint64_t pushes;
}amni_rsyncd_mod_t;
typedef struct{
    amni_rsyncd_mod_t mods[AMNI_RSYNCD_MAX];
    uint64_t adds;
    uint64_t pulls_total;
    uint64_t pushes_total;
    uint64_t rejected_dup_module;
    uint64_t rejected_readonly_write;
    uint64_t rejected_unknown;
    uint64_t rejected_full;
}amni_rsyncd_ctx_t;
void amni_rsyncd_init(amni_rsyncd_ctx_t* ctx);
int amni_rsyncd_add(amni_rsyncd_ctx_t* ctx, const char* name, const char* path, const char* auth_users, uint32_t read_only);
int amni_rsyncd_pull(amni_rsyncd_ctx_t* ctx, const char* name);
int amni_rsyncd_push(amni_rsyncd_ctx_t* ctx, const char* name);
uint32_t amni_rsyncd_count(const amni_rsyncd_ctx_t* ctx);
#endif
