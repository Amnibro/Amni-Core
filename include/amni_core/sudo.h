#ifndef AMNI_CORE_SUDO_H
#define AMNI_CORE_SUDO_H
#include <stdint.h>
#define AMNI_SUDO_MAX 16
#define AMNI_SUDO_USER_MAX 32
#define AMNI_SUDO_CMD_MAX 96
typedef struct{
    uint32_t in_use;
    char user[AMNI_SUDO_USER_MAX];
    char cmd[AMNI_SUDO_CMD_MAX];
    uint32_t nopasswd;
}amni_sudo_rule_t;
typedef struct{
    amni_sudo_rule_t rules[AMNI_SUDO_MAX];
    uint64_t adds;
    uint64_t allows;
    uint64_t denies;
    uint64_t rejected_dup_rule;
    uint64_t rejected_not_authed;
    uint64_t rejected_empty_cmd;
    uint64_t rejected_full;
}amni_sudo_ctx_t;
void amni_sudo_init(amni_sudo_ctx_t* ctx);
int amni_sudo_add(amni_sudo_ctx_t* ctx, const char* user, const char* cmd, uint32_t nopasswd);
int amni_sudo_check(amni_sudo_ctx_t* ctx, const char* user, const char* cmd, uint32_t authed);
uint32_t amni_sudo_count(const amni_sudo_ctx_t* ctx);
#endif
