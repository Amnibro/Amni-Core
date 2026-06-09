#ifndef AMNI_CORE_ACCOUNT_H
#define AMNI_CORE_ACCOUNT_H
#include <stdint.h>
#define AMNI_ACCT_MAX_USERS 64u
#define AMNI_ACCT_MAX_GROUPS 32u
#define AMNI_ACCT_MAX_SESSIONS 16u
#define AMNI_ACCT_MAX_GROUPS_PER_USER 8u
#define AMNI_ACCT_NAME_MAX 32u
#define AMNI_ACCT_HASH_BYTES 32u
#define AMNI_ACCT_SALT_BYTES 16u
#define AMNI_ACCT_KDF_ROUNDS 4096u
#define AMNI_ACCT_CAP_LOGIN     0x1u
#define AMNI_ACCT_CAP_NETWORK   0x2u
#define AMNI_ACCT_CAP_INSTALL   0x4u
#define AMNI_ACCT_CAP_ADMIN     0x8u
#define AMNI_ACCT_CAP_DEBUG     0x10u
typedef struct{
    uint32_t uid;
    uint32_t in_use;
    uint32_t locked;
    uint32_t caps;
    uint32_t groups[AMNI_ACCT_MAX_GROUPS_PER_USER];
    uint32_t group_count;
    uint8_t hash[AMNI_ACCT_HASH_BYTES];
    uint8_t salt[AMNI_ACCT_SALT_BYTES];
    char name[AMNI_ACCT_NAME_MAX];
    uint64_t created_ms;
    uint64_t last_login_ms;
    uint32_t failed_logins;
}amni_acct_user_t;
typedef struct{
    uint32_t gid;
    uint32_t in_use;
    char name[AMNI_ACCT_NAME_MAX];
}amni_acct_group_t;
typedef struct{
    uint32_t sid;
    uint32_t in_use;
    uint32_t uid;
    uint64_t started_ms;
    uint64_t last_active_ms;
    uint32_t caps_effective;
}amni_acct_session_t;
typedef struct{
    amni_acct_user_t users[AMNI_ACCT_MAX_USERS];
    amni_acct_group_t groups[AMNI_ACCT_MAX_GROUPS];
    amni_acct_session_t sessions[AMNI_ACCT_MAX_SESSIONS];
    uint32_t next_uid;
    uint32_t next_gid;
    uint32_t next_sid;
    uint64_t now_ms;
    uint64_t logins_ok;
    uint64_t logins_fail;
}amni_acct_ctx_t;
void amni_acct_init(amni_acct_ctx_t* ctx);
uint32_t amni_acct_group_create(amni_acct_ctx_t* ctx, const char* name);
uint32_t amni_acct_user_create(amni_acct_ctx_t* ctx, const char* name, const char* password, uint32_t caps);
int amni_acct_user_add_group(amni_acct_ctx_t* ctx, uint32_t uid, uint32_t gid);
int amni_acct_user_set_password(amni_acct_ctx_t* ctx, uint32_t uid, const char* password);
int amni_acct_user_lock(amni_acct_ctx_t* ctx, uint32_t uid, int locked);
amni_acct_user_t* amni_acct_user_find(amni_acct_ctx_t* ctx, uint32_t uid);
amni_acct_user_t* amni_acct_user_find_name(amni_acct_ctx_t* ctx, const char* name);
uint32_t amni_acct_login(amni_acct_ctx_t* ctx, const char* name, const char* password);
int amni_acct_logout(amni_acct_ctx_t* ctx, uint32_t sid);
amni_acct_session_t* amni_acct_session_find(amni_acct_ctx_t* ctx, uint32_t sid);
int amni_acct_session_has_cap(amni_acct_ctx_t* ctx, uint32_t sid, uint32_t cap);
void amni_acct_advance(amni_acct_ctx_t* ctx, uint64_t delta_ms);
#endif
