#ifndef AMNI_CORE_MLS_H
#define AMNI_CORE_MLS_H
#include <stdint.h>
#define AMNI_MLS_MAX_GROUPS 16u
#define AMNI_MLS_MAX_MSGS 32u
typedef struct { uint32_t sender; uint32_t epoch; } amni_mls_msg_t;
typedef struct { char id[32]; uint32_t epoch; amni_mls_msg_t msgs[AMNI_MLS_MAX_MSGS]; uint32_t n_msgs; } amni_mls_group_t;
typedef struct { amni_mls_group_t groups[AMNI_MLS_MAX_GROUPS]; uint32_t n_groups; uint32_t commits; uint32_t rejected_stale_epoch; } amni_mls_t;
void amni_mls_init(amni_mls_t*);
uint32_t amni_mls_create_group(amni_mls_t*, const char*);
uint32_t amni_mls_commit(amni_mls_t*, uint32_t);
uint32_t amni_mls_send(amni_mls_t*, uint32_t, uint32_t, uint32_t);
#endif
