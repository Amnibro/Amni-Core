#ifndef AMNI_CORE_AVAHI_H
#define AMNI_CORE_AVAHI_H
#include <stdint.h>
#define AMNI_AVAHI_MAX 16u
#define AMNI_AVAHI_NAME_MAX 48u
#define AMNI_AVAHI_TYPE_MAX 32u
#define AMNI_AVAHI_TXT_MAX 64u
typedef struct{
    uint32_t in_use;
    uint32_t port;
    char name[AMNI_AVAHI_NAME_MAX];
    char type[AMNI_AVAHI_TYPE_MAX];
    char txt[AMNI_AVAHI_TXT_MAX];
}amni_avahi_svc_t;
typedef struct{
    amni_avahi_svc_t svcs[AMNI_AVAHI_MAX];
    uint64_t publishes;
    uint64_t withdraws;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_port;
    uint64_t rejected_txt_overflow;
}amni_avahi_ctx_t;
void amni_avahi_init(amni_avahi_ctx_t* ctx);
int amni_avahi_publish(amni_avahi_ctx_t* ctx, const char* name, const char* type, uint32_t port, const char* txt);
int amni_avahi_withdraw(amni_avahi_ctx_t* ctx, const char* name, const char* type);
uint32_t amni_avahi_count(const amni_avahi_ctx_t* ctx);
#endif
