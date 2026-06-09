#ifndef AMNI_CORE_DOVECOT_H
#define AMNI_CORE_DOVECOT_H
#include <stdint.h>
#define AMNI_DOVECOT_MAX 8
#define AMNI_DOVECOT_USER_MAX 24
#define AMNI_DOVECOT_PROTO_IMAP 0u
#define AMNI_DOVECOT_PROTO_POP3 1u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_DOVECOT_USER_MAX];
    uint32_t proto;
    uint32_t authed;
    uint64_t fetches;
}amni_dovecot_sess_t;
typedef struct{
    amni_dovecot_sess_t sess[AMNI_DOVECOT_MAX];
    uint32_t next_id;
    uint64_t connects;
    uint64_t auths;
    uint64_t fetches_total;
    uint64_t closes;
    uint64_t rejected_bad_proto;
    uint64_t rejected_not_authed;
    uint64_t rejected_empty_user;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_dovecot_ctx_t;
void amni_dovecot_init(amni_dovecot_ctx_t* ctx);
uint32_t amni_dovecot_connect(amni_dovecot_ctx_t* ctx, const char* user, uint32_t proto);
int amni_dovecot_auth(amni_dovecot_ctx_t* ctx, uint32_t id);
int amni_dovecot_fetch(amni_dovecot_ctx_t* ctx, uint32_t id);
int amni_dovecot_close(amni_dovecot_ctx_t* ctx, uint32_t id);
#endif
