#ifndef AMNI_CORE_POLKIT_AUTHZ_H
#define AMNI_CORE_POLKIT_AUTHZ_H
#include <stdint.h>
#define AMNI_POLKIT_ACTIONS_MAX 16u
#define AMNI_POLKIT_ACTION_MAX 48u
typedef enum{
    AMNI_POLKIT_NO=0,
    AMNI_POLKIT_YES=1,
    AMNI_POLKIT_AUTH_SELF=2,
    AMNI_POLKIT_AUTH_ADMIN=3
}amni_polkit_rule_t;
typedef enum{
    AMNI_POLKIT_RESULT_ALLOW=0,
    AMNI_POLKIT_RESULT_DENY=1,
    AMNI_POLKIT_RESULT_CHALLENGE_SELF=2,
    AMNI_POLKIT_RESULT_CHALLENGE_ADMIN=3
}amni_polkit_result_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char action[AMNI_POLKIT_ACTION_MAX];
    amni_polkit_rule_t active;
    amni_polkit_rule_t inactive;
    amni_polkit_rule_t any;
}amni_polkit_action_t;
typedef struct{
    amni_polkit_action_t actions[AMNI_POLKIT_ACTIONS_MAX];
    uint32_t next_id;
    uint64_t checks;
    uint64_t allows;
    uint64_t denies;
    uint64_t challenges;
    uint64_t rejected_unknown;
}amni_polkit_ctx_t;
void amni_polkit_init(amni_polkit_ctx_t* ctx);
uint32_t amni_polkit_action_register(amni_polkit_ctx_t* ctx, const char* action, amni_polkit_rule_t active, amni_polkit_rule_t inactive, amni_polkit_rule_t any);
amni_polkit_result_t amni_polkit_check(amni_polkit_ctx_t* ctx, const char* action, uint32_t uid, uint32_t is_active_session);
#endif
