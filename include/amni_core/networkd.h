#ifndef AMNI_CORE_NETWORKD_H
#define AMNI_CORE_NETWORKD_H
#include <stdint.h>
#define AMNI_NETWORKD_MAX 8u
#define AMNI_NETWORKD_IFNAME_MAX 16u
#define AMNI_NETWORKD_DHCP 1u
#define AMNI_NETWORKD_STATIC 2u
typedef struct{
    uint32_t in_use;
    uint32_t up;
    uint32_t mode;
    uint32_t ipv4;
    uint32_t netmask;
    uint32_t gateway;
    char ifname[AMNI_NETWORKD_IFNAME_MAX];
}amni_networkd_iface_t;
typedef struct{
    amni_networkd_iface_t ifaces[AMNI_NETWORKD_MAX];
    uint64_t configures;
    uint64_t ups;
    uint64_t downs;
    uint64_t rejected_dup;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_bad_mode;
    uint64_t rejected_already_up;
    uint64_t rejected_not_up;
}amni_networkd_ctx_t;
void amni_networkd_init(amni_networkd_ctx_t* ctx);
int amni_networkd_configure(amni_networkd_ctx_t* ctx, const char* ifname, uint32_t mode, uint32_t ipv4, uint32_t netmask, uint32_t gateway);
int amni_networkd_up(amni_networkd_ctx_t* ctx, const char* ifname);
int amni_networkd_down(amni_networkd_ctx_t* ctx, const char* ifname);
int amni_networkd_remove(amni_networkd_ctx_t* ctx, const char* ifname);
uint32_t amni_networkd_count(const amni_networkd_ctx_t* ctx);
uint32_t amni_networkd_up_count(const amni_networkd_ctx_t* ctx);
#endif
