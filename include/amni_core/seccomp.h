#ifndef AMNI_CORE_SECCOMP_H
#define AMNI_CORE_SECCOMP_H
#include <stdint.h>
#define AMNI_SECCOMP_FILTERS_MAX 8u
#define AMNI_SECCOMP_RULES_MAX 64u
#define AMNI_SECCOMP_ACT_ALLOW 0u
#define AMNI_SECCOMP_ACT_DENY 1u
#define AMNI_SECCOMP_ACT_KILL 2u
typedef struct{
    uint32_t syscall_nr;
    uint32_t action;
}amni_seccomp_rule_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t pid;
    uint32_t default_action;
    uint32_t locked;
    amni_seccomp_rule_t rules[AMNI_SECCOMP_RULES_MAX];
    uint32_t rule_count;
    uint64_t allowed;
    uint64_t denied;
    uint64_t killed;
}amni_seccomp_filter_t;
typedef struct{
    amni_seccomp_filter_t filters[AMNI_SECCOMP_FILTERS_MAX];
    uint32_t next_id;
    uint64_t rejected_full;
    uint64_t rejected_locked;
    uint64_t rejected_relax;
}amni_seccomp_ctx_t;
void amni_seccomp_init(amni_seccomp_ctx_t* ctx);
uint32_t amni_seccomp_create(amni_seccomp_ctx_t* ctx, uint32_t pid, uint32_t default_action);
amni_seccomp_filter_t* amni_seccomp_find(amni_seccomp_ctx_t* ctx, uint32_t id);
int amni_seccomp_add_rule(amni_seccomp_ctx_t* ctx, uint32_t id, uint32_t syscall_nr, uint32_t action);
int amni_seccomp_lock(amni_seccomp_ctx_t* ctx, uint32_t id);
uint32_t amni_seccomp_check(amni_seccomp_ctx_t* ctx, uint32_t id, uint32_t syscall_nr);
#endif
