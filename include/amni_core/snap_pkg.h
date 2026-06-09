#ifndef AMNI_CORE_SNAP_PKG_H
#define AMNI_CORE_SNAP_PKG_H
#include <stdint.h>
#define AMNI_SNAP_MAX 8u
#define AMNI_SNAP_NAME_MAX 48u
#define AMNI_SNAP_VER_MAX 32u
#define AMNI_SNAP_CONF_STRICT  0u
#define AMNI_SNAP_CONF_CLASSIC 1u
#define AMNI_SNAP_CONF_DEVMODE 2u
#define AMNI_SNAP_CHAN_STABLE    0u
#define AMNI_SNAP_CHAN_CANDIDATE 1u
#define AMNI_SNAP_CHAN_BETA      2u
#define AMNI_SNAP_CHAN_EDGE      3u
typedef struct{
    uint32_t in_use;
    uint32_t confinement;
    uint32_t channel;
    uint32_t revision;
    char name[AMNI_SNAP_NAME_MAX];
    char version[AMNI_SNAP_VER_MAX];
}amni_snap_pkg_t;
typedef struct{
    amni_snap_pkg_t pkgs[AMNI_SNAP_MAX];
    uint64_t installs;
    uint64_t removes;
    uint64_t refreshes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_confinement;
    uint64_t rejected_bad_channel;
}amni_snap_ctx_t;
void amni_snap_init(amni_snap_ctx_t* ctx);
int amni_snap_install(amni_snap_ctx_t* ctx, const char* name, const char* version, uint32_t confinement, uint32_t channel);
int amni_snap_remove(amni_snap_ctx_t* ctx, const char* name);
int amni_snap_refresh(amni_snap_ctx_t* ctx, const char* name, const char* new_version);
uint32_t amni_snap_revision_of(const amni_snap_ctx_t* ctx, const char* name);
uint32_t amni_snap_count(const amni_snap_ctx_t* ctx);
#endif
