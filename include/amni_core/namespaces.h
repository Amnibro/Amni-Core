#ifndef AMNI_CORE_NAMESPACES_H
#define AMNI_CORE_NAMESPACES_H
#include <stdint.h>
#define AMNI_NS_TYPE_PID 0u
#define AMNI_NS_TYPE_MNT 1u
#define AMNI_NS_TYPE_NET 2u
#define AMNI_NS_TYPE_UTS 3u
#define AMNI_NS_TYPE_IPC 4u
#define AMNI_NS_TYPE_USER 5u
#define AMNI_NS_TYPES 6u
#define AMNI_NS_PER_TYPE_MAX 8u
#define AMNI_NS_MEMBERS_MAX 16u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t type;
    uint32_t parent_id;
    uint32_t init_pid;
    uint32_t members[AMNI_NS_MEMBERS_MAX];
    uint32_t member_count;
}amni_ns_t;
typedef struct{
    amni_ns_t nsset[AMNI_NS_TYPES][AMNI_NS_PER_TYPE_MAX];
    uint32_t next_id;
    uint64_t unshares;
    uint64_t rejected_bad_type;
    uint64_t rejected_full;
    uint64_t rejected_kill_init;
}amni_ns_ctx_t;
void amni_ns_init(amni_ns_ctx_t* ctx);
uint32_t amni_ns_unshare(amni_ns_ctx_t* ctx, uint32_t type, uint32_t parent_id, uint32_t init_pid);
int amni_ns_join(amni_ns_ctx_t* ctx, uint32_t type, uint32_t ns_id, uint32_t pid);
int amni_ns_leave(amni_ns_ctx_t* ctx, uint32_t type, uint32_t ns_id, uint32_t pid);
int amni_ns_can_kill(const amni_ns_ctx_t* ctx, uint32_t ns_id, uint32_t killer_pid, uint32_t target_pid);
uint32_t amni_ns_count(const amni_ns_ctx_t* ctx, uint32_t type);
amni_ns_t* amni_ns_find(amni_ns_ctx_t* ctx, uint32_t type, uint32_t id);
#endif
