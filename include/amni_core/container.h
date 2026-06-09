#ifndef AMNI_CORE_CONTAINER_H
#define AMNI_CORE_CONTAINER_H
#include <stdint.h>
#include "amni_core/capabilities.h"
#define AMNI_CONTAINER_MAX 8u
#define AMNI_CONTAINER_NAME_MAX 32u
#define AMNI_CONTAINER_PATH_MAX 128u
#define AMNI_CONTAINER_STATE_NEW 0u
#define AMNI_CONTAINER_STATE_RUNNING 1u
#define AMNI_CONTAINER_STATE_STOPPED 2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_CONTAINER_NAME_MAX];
    char rootfs[AMNI_CONTAINER_PATH_MAX];
    uint32_t pid_ns;
    uint32_t mnt_ns;
    uint32_t net_ns;
    uint32_t cgroup_id;
    uint32_t seccomp_id;
    uint64_t cap_bounding;
    uint32_t state;
    uint32_t init_pid;
    uint32_t share_pid_ns_with_init;
}amni_container_t;
typedef struct{
    amni_container_t cs[AMNI_CONTAINER_MAX];
    uint32_t next_id;
    uint64_t starts;
    uint64_t rejected_full;
    uint64_t rejected_no_rootfs;
    uint64_t rejected_escape_pattern;
    uint64_t rejected_bad_state;
}amni_container_ctx_t;
void amni_container_init(amni_container_ctx_t* ctx);
uint32_t amni_container_create(amni_container_ctx_t* ctx, const char* name);
amni_container_t* amni_container_find(amni_container_ctx_t* ctx, uint32_t id);
int amni_container_set_rootfs(amni_container_ctx_t* ctx, uint32_t id, const char* path);
int amni_container_set_namespaces(amni_container_ctx_t* ctx, uint32_t id, uint32_t pid_ns, uint32_t mnt_ns, uint32_t net_ns, uint32_t share_pid_with_init);
int amni_container_set_cgroup(amni_container_ctx_t* ctx, uint32_t id, uint32_t cgroup_id);
int amni_container_set_seccomp(amni_container_ctx_t* ctx, uint32_t id, uint32_t seccomp_id);
int amni_container_set_caps(amni_container_ctx_t* ctx, uint32_t id, uint64_t bounding);
int amni_container_start(amni_container_ctx_t* ctx, uint32_t id, uint32_t init_pid);
int amni_container_stop(amni_container_ctx_t* ctx, uint32_t id);
#endif
