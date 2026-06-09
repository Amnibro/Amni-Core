#ifndef AMNI_CORE_VSFTPD_H
#define AMNI_CORE_VSFTPD_H
#include <stdint.h>
#define AMNI_VSFTPD_MAX 8
#define AMNI_VSFTPD_USER_MAX 24
#define AMNI_VSFTPD_MODE_PASSIVE 0u
#define AMNI_VSFTPD_MODE_ACTIVE  1u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_VSFTPD_USER_MAX];
    uint32_t anonymous;
    uint32_t authed;
    uint32_t mode;
    uint64_t bytes_up;
    uint64_t bytes_down;
}amni_vsftpd_sess_t;
typedef struct{
    amni_vsftpd_sess_t sess[AMNI_VSFTPD_MAX];
    uint32_t next_id;
    uint32_t anon_allowed;
    uint64_t connects;
    uint64_t auths;
    uint64_t uploads;
    uint64_t downloads;
    uint64_t closes;
    uint64_t rejected_bad_mode;
    uint64_t rejected_not_authed;
    uint64_t rejected_anon_denied;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_vsftpd_ctx_t;
void amni_vsftpd_init(amni_vsftpd_ctx_t* ctx, uint32_t anon_allowed);
uint32_t amni_vsftpd_connect(amni_vsftpd_ctx_t* ctx, const char* user, uint32_t anonymous);
int amni_vsftpd_auth(amni_vsftpd_ctx_t* ctx, uint32_t id);
int amni_vsftpd_set_mode(amni_vsftpd_ctx_t* ctx, uint32_t id, uint32_t mode);
int amni_vsftpd_upload(amni_vsftpd_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_vsftpd_download(amni_vsftpd_ctx_t* ctx, uint32_t id, uint64_t bytes);
int amni_vsftpd_close(amni_vsftpd_ctx_t* ctx, uint32_t id);
#endif
