#ifndef AMNI_CORE_HOSTNAMED_H
#define AMNI_CORE_HOSTNAMED_H
#include <stdint.h>
#define AMNI_HOSTNAMED_HOSTNAME_MAX 64u
#define AMNI_HOSTNAMED_PRETTY_MAX 64u
#define AMNI_HOSTNAMED_ICON_MAX 32u
#define AMNI_HOSTNAMED_CHASSIS_UNKNOWN  0u
#define AMNI_HOSTNAMED_CHASSIS_DESKTOP  1u
#define AMNI_HOSTNAMED_CHASSIS_LAPTOP   2u
#define AMNI_HOSTNAMED_CHASSIS_SERVER   3u
#define AMNI_HOSTNAMED_CHASSIS_TABLET   4u
#define AMNI_HOSTNAMED_CHASSIS_HANDSET  5u
#define AMNI_HOSTNAMED_CHASSIS_VM       6u
typedef struct{
    uint32_t chassis;
    char hostname[AMNI_HOSTNAMED_HOSTNAME_MAX];
    char pretty[AMNI_HOSTNAMED_PRETTY_MAX];
    char icon[AMNI_HOSTNAMED_ICON_MAX];
    uint64_t hostname_sets;
    uint64_t pretty_sets;
    uint64_t chassis_sets;
    uint64_t rejected_empty_hostname;
    uint64_t rejected_bad_chassis;
}amni_hostnamed_ctx_t;
void amni_hostnamed_init(amni_hostnamed_ctx_t* ctx);
int amni_hostnamed_set_hostname(amni_hostnamed_ctx_t* ctx, const char* name);
int amni_hostnamed_set_pretty(amni_hostnamed_ctx_t* ctx, const char* pretty);
int amni_hostnamed_set_icon(amni_hostnamed_ctx_t* ctx, const char* icon);
int amni_hostnamed_set_chassis(amni_hostnamed_ctx_t* ctx, uint32_t chassis);
const char* amni_hostnamed_hostname(const amni_hostnamed_ctx_t* ctx);
uint32_t amni_hostnamed_chassis(const amni_hostnamed_ctx_t* ctx);
#endif
