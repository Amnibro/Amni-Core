#ifndef AMNI_CORE_POLKITD_H
#define AMNI_CORE_POLKITD_H
#include <stdint.h>
#define AMNI_PKD_MAX 16
#define AMNI_PKD_ACTION_MAX 48
#define AMNI_PKD_USER_MAX 32
#define AMNI_PKD_RESULT_NO         0u
#define AMNI_PKD_RESULT_AUTH       1u
#define AMNI_PKD_RESULT_AUTH_ADMIN 2u
#define AMNI_PKD_RESULT_YES        3u
typedef struct{
    uint32_t in_use;
    char user[AMNI_PKD_USER_MAX];
    char action[AMNI_PKD_ACTION_MAX];
    uint32_t result;
}amni_pkd_rule_t;
typedef struct{
    amni_pkd_rule_t rules[AMNI_PKD_MAX];
    uint64_t adds;
    uint64_t allows;
    uint64_t denies;
    uint64_t rejected_bad_action;
    uint64_t rejected_dup_rule;
    uint64_t rejected_not_authed;
    uint64_t rejected_full;
}amni_pkd_ctx_t;
void amni_pkd_init(amni_pkd_ctx_t* ctx);
int amni_pkd_add(amni_pkd_ctx_t* ctx, const char* user, const char* action, uint32_t result);
int amni_pkd_check(amni_pkd_ctx_t* ctx, const char* user, const char* action, uint32_t authed, uint32_t is_admin);
uint32_t amni_pkd_count(const amni_pkd_ctx_t* ctx);
#endif
