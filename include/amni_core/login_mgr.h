#ifndef AMNI_CORE_LOGIN_MGR_H
#define AMNI_CORE_LOGIN_MGR_H
#include <stdint.h>
#define AMNI_LOGIN_USERS_MAX 16u
#define AMNI_LOGIN_NAME_MAX 32u
#define AMNI_LOGIN_PASS_MAX 64u
#define AMNI_LOGIN_MAX_BAD 5u
#define AMNI_LOGIN_STATE_GREETER 0u
#define AMNI_LOGIN_STATE_AUTH_OK 1u
#define AMNI_LOGIN_STATE_LOCKED 2u
typedef struct{
    uint32_t in_use;
    uint32_t uid;
    char name[AMNI_LOGIN_NAME_MAX];
    char pass[AMNI_LOGIN_PASS_MAX];
    uint32_t bad_count;
    uint32_t state;
}amni_login_user_t;
typedef struct{
    amni_login_user_t users[AMNI_LOGIN_USERS_MAX];
    uint32_t next_uid;
    uint64_t logins_ok;
    uint64_t logins_bad;
    uint64_t lockouts;
    uint64_t rejected_full;
    uint64_t rejected_dup_name;
    uint64_t rejected_locked;
}amni_login_ctx_t;
void amni_login_init(amni_login_ctx_t* ctx);
uint32_t amni_login_register(amni_login_ctx_t* ctx, const char* name, const char* pass);
amni_login_user_t* amni_login_find_uid(amni_login_ctx_t* ctx, uint32_t uid);
amni_login_user_t* amni_login_find_name(amni_login_ctx_t* ctx, const char* name);
int amni_login_authenticate(amni_login_ctx_t* ctx, const char* name, const char* pass);
int amni_login_unlock_admin(amni_login_ctx_t* ctx, uint32_t uid);
#endif
