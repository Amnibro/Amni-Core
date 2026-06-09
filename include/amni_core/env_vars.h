#ifndef AMNI_CORE_ENV_VARS_H
#define AMNI_CORE_ENV_VARS_H
#include <stdint.h>
#define AMNI_ENV_MAX 32u
#define AMNI_ENV_NAME_MAX 64u
#define AMNI_ENV_VALUE_MAX 128u
typedef struct{
    uint32_t in_use;
    uint32_t exported;
    char name[AMNI_ENV_NAME_MAX];
    char value[AMNI_ENV_VALUE_MAX];
}amni_env_var_t;
typedef struct{
    amni_env_var_t vars[AMNI_ENV_MAX];
    uint64_t sets;
    uint64_t unsets;
    uint64_t rejected_full;
    uint64_t rejected_empty_name;
    uint64_t rejected_unknown;
}amni_env_ctx_t;
void amni_env_init(amni_env_ctx_t* ctx);
int amni_env_set(amni_env_ctx_t* ctx, const char* name, const char* value, int exported);
int amni_env_unset(amni_env_ctx_t* ctx, const char* name);
const char* amni_env_get(const amni_env_ctx_t* ctx, const char* name);
uint32_t amni_env_count(const amni_env_ctx_t* ctx);
uint32_t amni_env_exported_count(const amni_env_ctx_t* ctx);
#endif
