#ifndef AMNI_CORE_GDM_H
#define AMNI_CORE_GDM_H
#include <stdint.h>
#define AMNI_GDM_MAX 4
#define AMNI_GDM_USER_MAX 32
#define AMNI_GDM_STATE_GREETER 0u
#define AMNI_GDM_STATE_AUTH    1u
#define AMNI_GDM_STATE_ACTIVE  2u
#define AMNI_GDM_STATE_CLOSED  3u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_GDM_USER_MAX];
    uint32_t state;
    uint32_t auto_login;
}amni_gdm_sess_t;
typedef struct{
    amni_gdm_sess_t sess[AMNI_GDM_MAX];
    uint32_t next_id;
    uint32_t greeter_up;
    uint64_t greeter_starts;
    uint64_t greeter_stops;
    uint64_t logins;
    uint64_t state_changes;
    uint64_t closes;
    uint64_t rejected_bad_state;
    uint64_t rejected_unknown_session;
    uint64_t rejected_full;
    uint64_t rejected_no_greeter;
}amni_gdm_ctx_t;
void amni_gdm_init(amni_gdm_ctx_t* ctx);
void amni_gdm_start_greeter(amni_gdm_ctx_t* ctx);
void amni_gdm_stop_greeter(amni_gdm_ctx_t* ctx);
uint32_t amni_gdm_begin_login(amni_gdm_ctx_t* ctx, const char* user, uint32_t auto_login);
int amni_gdm_set_state(amni_gdm_ctx_t* ctx, uint32_t id, uint32_t state);
int amni_gdm_close(amni_gdm_ctx_t* ctx, uint32_t id);
uint32_t amni_gdm_active(const amni_gdm_ctx_t* ctx);
#endif
