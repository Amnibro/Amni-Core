#ifndef AMNI_CORE_PAM_H
#define AMNI_CORE_PAM_H
#include <stdint.h>
#define AMNI_PAM_MAX 16
#define AMNI_PAM_SVC_MAX 32
#define AMNI_PAM_USER_MAX 32
#define AMNI_PAM_RESULT_SUCCESS 0u
#define AMNI_PAM_RESULT_DENY    1u
#define AMNI_PAM_RESULT_ERROR   2u
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char service[AMNI_PAM_SVC_MAX];
    char user[AMNI_PAM_USER_MAX];
    uint32_t last_result;
    uint32_t auth_ok;
}amni_pam_sess_t;
typedef struct{
    amni_pam_sess_t sess[AMNI_PAM_MAX];
    uint32_t next_id;
    uint64_t starts;
    uint64_t authsuccess;
    uint64_t authdeny;
    uint64_t autherror;
    uint64_t ends;
    uint64_t rejected_unknown_service;
    uint64_t rejected_stack_full;
    uint64_t rejected_bad_result;
    uint64_t rejected_unknown;
}amni_pam_ctx_t;
void amni_pam_init(amni_pam_ctx_t* ctx);
uint32_t amni_pam_start(amni_pam_ctx_t* ctx, const char* service, const char* user);
int amni_pam_auth(amni_pam_ctx_t* ctx, uint32_t id, uint32_t result);
int amni_pam_end(amni_pam_ctx_t* ctx, uint32_t id);
uint32_t amni_pam_active(const amni_pam_ctx_t* ctx);
#endif
