#ifndef AMNI_CORE_QUOTA_H
#define AMNI_CORE_QUOTA_H
#include <stdint.h>
#define AMNI_QUOTA_USERS_MAX 64u
#define AMNI_QUOTA_GRACE_MAX_SEC 604800u
typedef struct{
    uint32_t in_use;
    uint32_t uid;
    uint64_t soft_bytes;
    uint64_t hard_bytes;
    uint64_t used_bytes;
    uint64_t grace_sec;
    uint64_t over_soft_since_ms;
    uint64_t over_grace_violations;
}amni_quota_user_t;
typedef struct{
    amni_quota_user_t users[AMNI_QUOTA_USERS_MAX];
    uint64_t now_ms;
    uint64_t rejected_hard;
    uint64_t rejected_bad_limits;
    uint64_t rejected_full;
}amni_quota_ctx_t;
void amni_quota_init(amni_quota_ctx_t* ctx);
int amni_quota_configure(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t soft_bytes, uint64_t hard_bytes, uint64_t grace_sec);
int amni_quota_charge(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t delta_bytes);
int amni_quota_release(amni_quota_ctx_t* ctx, uint32_t uid, uint64_t delta_bytes);
amni_quota_user_t* amni_quota_find(amni_quota_ctx_t* ctx, uint32_t uid);
void amni_quota_advance(amni_quota_ctx_t* ctx, uint64_t delta_ms);
#endif
