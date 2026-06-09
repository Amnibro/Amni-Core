#ifndef AMNI_CORE_MAC_H
#define AMNI_CORE_MAC_H
#include <stdint.h>
#define AMNI_MAC_PROFILES_MAX 16u
#define AMNI_MAC_RULES_MAX 32u
#define AMNI_MAC_NAME_MAX 32u
#define AMNI_MAC_PATH_MAX 64u
#define AMNI_MAC_OP_READ 1u
#define AMNI_MAC_OP_WRITE 2u
#define AMNI_MAC_OP_EXEC 4u
#define AMNI_MAC_OP_CONNECT 8u
#define AMNI_MAC_OP_BIND 16u
#define AMNI_MAC_MODE_PERMISSIVE 0u
#define AMNI_MAC_MODE_ENFORCING 1u
typedef struct{
    uint32_t in_use;
    char path_prefix[AMNI_MAC_PATH_MAX];
    uint32_t allow_ops;
}amni_mac_rule_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_MAC_NAME_MAX];
    uint32_t mode;
    amni_mac_rule_t rules[AMNI_MAC_RULES_MAX];
    uint32_t rule_count;
    uint64_t allows;
    uint64_t denies;
}amni_mac_profile_t;
typedef struct{
    amni_mac_profile_t profiles[AMNI_MAC_PROFILES_MAX];
    uint32_t next_id;
    uint64_t rejected_full;
    uint64_t rejected_rules_full;
}amni_mac_ctx_t;
void amni_mac_init(amni_mac_ctx_t* ctx);
uint32_t amni_mac_create(amni_mac_ctx_t* ctx, const char* name, uint32_t mode);
amni_mac_profile_t* amni_mac_find(amni_mac_ctx_t* ctx, uint32_t id);
int amni_mac_set_mode(amni_mac_ctx_t* ctx, uint32_t id, uint32_t mode);
int amni_mac_add_rule(amni_mac_ctx_t* ctx, uint32_t id, const char* path_prefix, uint32_t allow_ops);
int amni_mac_check(amni_mac_ctx_t* ctx, uint32_t id, const char* path, uint32_t op);
#endif
