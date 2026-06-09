#ifndef AMNI_CORE_UFW_H
#define AMNI_CORE_UFW_H
#include <stdint.h>
#define AMNI_UFW_MAX 16
#define AMNI_UFW_DIR_IN   0u
#define AMNI_UFW_DIR_OUT  1u
#define AMNI_UFW_ACT_ALLOW 0u
#define AMNI_UFW_ACT_DENY  1u
#define AMNI_UFW_PROTO_TCP 0u
#define AMNI_UFW_PROTO_UDP 1u
typedef struct{
    uint32_t in_use;
    uint32_t direction;
    uint32_t action;
    uint32_t port;
    uint32_t proto;
}amni_ufw_rule_t;
typedef struct{
    amni_ufw_rule_t rules[AMNI_UFW_MAX];
    uint32_t enabled;
    uint64_t adds;
    uint64_t allows;
    uint64_t denies;
    uint64_t default_allows;
    uint64_t rejected_bad_direction;
    uint64_t rejected_bad_action;
    uint64_t rejected_bad_proto;
    uint64_t rejected_bad_port;
    uint64_t rejected_full;
}amni_ufw_ctx_t;
void amni_ufw_init(amni_ufw_ctx_t* ctx);
void amni_ufw_enable(amni_ufw_ctx_t* ctx);
void amni_ufw_disable(amni_ufw_ctx_t* ctx);
int amni_ufw_add(amni_ufw_ctx_t* ctx, uint32_t direction, uint32_t action, uint32_t port, uint32_t proto);
int amni_ufw_check(amni_ufw_ctx_t* ctx, uint32_t direction, uint32_t port, uint32_t proto);
uint32_t amni_ufw_count(const amni_ufw_ctx_t* ctx);
#endif
