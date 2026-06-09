#ifndef AMNI_CORE_SCREEN_LOCK_H
#define AMNI_CORE_SCREEN_LOCK_H
#include <stdint.h>
#define AMNI_SCRLOCK_MAX_BAD 5u
typedef struct{
    uint32_t locked;
    uint32_t locker_uid;
    uint32_t bad_count;
    uint32_t backoff_until_ms;
    uint64_t now_ms;
    uint64_t idle_threshold_ms;
    uint64_t last_activity_ms;
    uint64_t locks;
    uint64_t unlocks;
    uint64_t auto_locks;
    uint64_t rejected_wrong_uid;
    uint64_t rejected_backoff;
    uint64_t rejected_already;
}amni_scrlock_ctx_t;
void amni_scrlock_init(amni_scrlock_ctx_t* ctx, uint64_t idle_threshold_ms);
void amni_scrlock_advance(amni_scrlock_ctx_t* ctx, uint64_t delta_ms);
void amni_scrlock_activity(amni_scrlock_ctx_t* ctx);
int amni_scrlock_lock(amni_scrlock_ctx_t* ctx, uint32_t uid);
int amni_scrlock_tick(amni_scrlock_ctx_t* ctx, uint32_t active_uid);
int amni_scrlock_unlock(amni_scrlock_ctx_t* ctx, uint32_t uid, int auth_ok);
int amni_scrlock_is_locked(const amni_scrlock_ctx_t* ctx);
#endif
