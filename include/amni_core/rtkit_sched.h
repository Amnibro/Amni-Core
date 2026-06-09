#ifndef AMNI_CORE_RTKIT_SCHED_H
#define AMNI_CORE_RTKIT_SCHED_H
#include <stdint.h>
#define AMNI_RTKIT_MAX 16u
#define AMNI_RTKIT_PRIO_CEILING 20u
typedef struct{
    uint32_t in_use;
    uint32_t tid;
    uint32_t priority;
    uint32_t nice;
}amni_rtkit_grant_t;
typedef struct{
    amni_rtkit_grant_t grants[AMNI_RTKIT_MAX];
    uint32_t ceiling;
    uint64_t grants_ok;
    uint64_t revokes_ok;
    uint64_t rejected_above_ceiling;
    uint64_t rejected_dup_tid;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_tid;
}amni_rtkit_ctx_t;
void amni_rtkit_init(amni_rtkit_ctx_t* ctx);
int amni_rtkit_grant(amni_rtkit_ctx_t* ctx, uint32_t tid, uint32_t priority, uint32_t nice);
int amni_rtkit_revoke(amni_rtkit_ctx_t* ctx, uint32_t tid);
uint32_t amni_rtkit_priority_of(const amni_rtkit_ctx_t* ctx, uint32_t tid);
uint32_t amni_rtkit_count(const amni_rtkit_ctx_t* ctx);
#endif
