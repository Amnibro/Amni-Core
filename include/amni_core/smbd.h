#ifndef AMNI_CORE_SMBD_H
#define AMNI_CORE_SMBD_H
#include <stdint.h>
#define AMNI_SMBD_MAX 16
#define AMNI_SMBD_USER_MAX 24
#define AMNI_SMBD_SHARE_MAX 24
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_SMBD_USER_MAX];
    char share[AMNI_SMBD_SHARE_MAX];
    uint32_t authed;
    uint64_t bytes_tx;
    uint64_t bytes_rx;
}amni_smbd_sess_t;
typedef struct{
    amni_smbd_sess_t sess[AMNI_SMBD_MAX];
    uint32_t next_id;
    uint64_t connects;
    uint64_t auths;
    uint64_t disconnects;
    uint64_t reads;
    uint64_t writes;
    uint64_t rejected_dup_session;
    uint64_t rejected_bad_share;
    uint64_t rejected_not_authed;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_smbd_ctx_t;
void amni_smbd_init(amni_smbd_ctx_t* ctx);
uint32_t amni_smbd_connect(amni_smbd_ctx_t* ctx, const char* user, const char* share);
int amni_smbd_auth(amni_smbd_ctx_t* ctx, uint32_t id);
int amni_smbd_read(amni_smbd_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_smbd_write(amni_smbd_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_smbd_disconnect(amni_smbd_ctx_t* ctx, uint32_t id);
uint32_t amni_smbd_active(const amni_smbd_ctx_t* ctx);
#endif
