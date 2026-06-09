#ifndef AMNI_CORE_DROPBEAR_H
#define AMNI_CORE_DROPBEAR_H
#include <stdint.h>
#define AMNI_DROPBEAR_MAX 8u
#define AMNI_DROPBEAR_USER_MAX 24u
#define AMNI_DROPBEAR_ADDR_MAX 40u
#define AMNI_DROPBEAR_AUTH_PASSWORD 0u
#define AMNI_DROPBEAR_AUTH_PUBKEY   1u
typedef struct{
    uint32_t in_use;
    uint32_t session_id;
    uint32_t auth_method;
    uint32_t authed;
    uint32_t channel_count;
    char user[AMNI_DROPBEAR_USER_MAX];
    char addr[AMNI_DROPBEAR_ADDR_MAX];
}amni_dropbear_sess_t;
typedef struct{
    amni_dropbear_sess_t sess[AMNI_DROPBEAR_MAX];
    uint32_t next_id;
    uint64_t opens;
    uint64_t auths;
    uint64_t execs;
    uint64_t closes;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_auth;
    uint64_t rejected_not_authed;
}amni_dropbear_ctx_t;
void amni_dropbear_init(amni_dropbear_ctx_t* ctx);
uint32_t amni_dropbear_open(amni_dropbear_ctx_t* ctx, const char* user, const char* addr, uint32_t auth_method);
int amni_dropbear_auth(amni_dropbear_ctx_t* ctx, uint32_t session_id);
int amni_dropbear_exec(amni_dropbear_ctx_t* ctx, uint32_t session_id);
int amni_dropbear_close(amni_dropbear_ctx_t* ctx, uint32_t session_id);
uint32_t amni_dropbear_count(const amni_dropbear_ctx_t* ctx);
#endif
