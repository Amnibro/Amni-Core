#ifndef AMNI_CORE_LOGIND_H
#define AMNI_CORE_LOGIND_H
#include <stdint.h>
#define AMNI_LOGIND_MAX 8
#define AMNI_LOGIND_USER_MAX 32
#define AMNI_LOGIND_SEAT_MAX 16
#define AMNI_LOGIND_STATE_ACTIVE   0u
#define AMNI_LOGIND_STATE_INACTIVE 1u
#define AMNI_LOGIND_STATE_CLOSING  2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_LOGIND_USER_MAX];
    char seat[AMNI_LOGIND_SEAT_MAX];
    uint32_t state;
    uint32_t locked;
}amni_logind_sess_t;
typedef struct{
    amni_logind_sess_t sess[AMNI_LOGIND_MAX];
    uint32_t next_id;
    uint64_t creates;
    uint64_t state_changes;
    uint64_t locks;
    uint64_t unlocks;
    uint64_t closes;
    uint64_t rejected_bad_state;
    uint64_t rejected_unknown_session;
    uint64_t rejected_dup;
    uint64_t rejected_full;
}amni_logind_ctx_t;
void amni_logind_init(amni_logind_ctx_t* ctx);
uint32_t amni_logind_create(amni_logind_ctx_t* ctx, const char* user, const char* seat);
int amni_logind_set_state(amni_logind_ctx_t* ctx, uint32_t id, uint32_t state);
int amni_logind_lock(amni_logind_ctx_t* ctx, uint32_t id);
int amni_logind_unlock(amni_logind_ctx_t* ctx, uint32_t id);
int amni_logind_close(amni_logind_ctx_t* ctx, uint32_t id);
uint32_t amni_logind_active(const amni_logind_ctx_t* ctx);
#endif
