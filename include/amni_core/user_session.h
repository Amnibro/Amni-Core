#ifndef AMNI_CORE_USER_SESSION_H
#define AMNI_CORE_USER_SESSION_H
#include <stdint.h>
#define AMNI_USESS_MAX 4u
#define AMNI_USESS_PATH_MAX 64u
#define AMNI_USESS_ENV_MAX 16u
#define AMNI_USESS_KEY_MAX 32u
#define AMNI_USESS_VAL_MAX 64u
typedef struct{
    uint32_t in_use;
    char key[AMNI_USESS_KEY_MAX];
    char val[AMNI_USESS_VAL_MAX];
}amni_usess_env_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t uid;
    char xdg_runtime_dir[AMNI_USESS_PATH_MAX];
    char dbus_addr[AMNI_USESS_PATH_MAX];
    amni_usess_env_t env[AMNI_USESS_ENV_MAX];
    uint32_t env_count;
    uint32_t active;
}amni_usess_t;
typedef struct{
    amni_usess_t s[AMNI_USESS_MAX];
    uint32_t next_id;
    uint64_t opens;
    uint64_t closes;
    uint64_t rejected_dup_uid;
    uint64_t rejected_full;
    uint64_t rejected_env_full;
}amni_usess_ctx_t;
void amni_usess_init(amni_usess_ctx_t* ctx);
uint32_t amni_usess_open(amni_usess_ctx_t* ctx, uint32_t uid);
amni_usess_t* amni_usess_find(amni_usess_ctx_t* ctx, uint32_t id);
amni_usess_t* amni_usess_find_uid(amni_usess_ctx_t* ctx, uint32_t uid);
int amni_usess_setenv(amni_usess_ctx_t* ctx, uint32_t id, const char* key, const char* val);
const char* amni_usess_getenv(amni_usess_ctx_t* ctx, uint32_t id, const char* key);
int amni_usess_close(amni_usess_ctx_t* ctx, uint32_t id);
#endif
