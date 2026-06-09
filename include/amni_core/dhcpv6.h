#ifndef AMNI_CORE_DHCPV6_H
#define AMNI_CORE_DHCPV6_H
#include <stdint.h>
#include "amni_core/ipv6.h"
#define AMNI_DHCPV6_LEASES_MAX 4u
#define AMNI_DHCPV6_DUID_MAX 32u
#define AMNI_DHCPV6_LEASE_CAP_SEC 604800u
#define AMNI_DHCPV6_MSG_SOLICIT 1u
#define AMNI_DHCPV6_MSG_ADVERTISE 2u
#define AMNI_DHCPV6_MSG_REQUEST 3u
#define AMNI_DHCPV6_MSG_REPLY 7u
typedef struct{
    uint32_t in_use;
    uint32_t xid;
    uint8_t duid[AMNI_DHCPV6_DUID_MAX];
    uint32_t duid_len;
    amni_ipv6_addr_t assigned;
    uint32_t lifetime_sec;
    uint64_t issued_at_ms;
}amni_dhcpv6_lease_t;
typedef struct{
    amni_dhcpv6_lease_t leases[AMNI_DHCPV6_LEASES_MAX];
    uint64_t now_ms;
    uint64_t solicits_received;
    uint64_t replies_sent;
    uint64_t rejected_xid;
    uint64_t rejected_duid;
    uint64_t rejected_lifetime;
    uint64_t rejected_full;
}amni_dhcpv6_ctx_t;
void amni_dhcpv6_init(amni_dhcpv6_ctx_t* ctx);
int amni_dhcpv6_offer(amni_dhcpv6_ctx_t* ctx, uint32_t xid, const uint8_t* duid, uint32_t duid_len, const amni_ipv6_addr_t* addr, uint32_t lifetime_sec);
int amni_dhcpv6_confirm(amni_dhcpv6_ctx_t* ctx, uint32_t xid, const uint8_t* duid, uint32_t duid_len);
int amni_dhcpv6_release(amni_dhcpv6_ctx_t* ctx, const uint8_t* duid, uint32_t duid_len);
uint32_t amni_dhcpv6_lease_count(const amni_dhcpv6_ctx_t* ctx);
void amni_dhcpv6_advance(amni_dhcpv6_ctx_t* ctx, uint64_t delta_ms);
#endif
