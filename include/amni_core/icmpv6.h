#ifndef AMNI_CORE_ICMPV6_H
#define AMNI_CORE_ICMPV6_H
#include <stdint.h>
#include "amni_core/ipv6.h"
#define AMNI_ICMPV6_TYPE_DEST_UNREACH 1u
#define AMNI_ICMPV6_TYPE_TIME_EXCEEDED 3u
#define AMNI_ICMPV6_TYPE_ECHO_REQ 128u
#define AMNI_ICMPV6_TYPE_ECHO_REP 129u
#define AMNI_ICMPV6_TYPE_RS 133u
#define AMNI_ICMPV6_TYPE_RA 134u
#define AMNI_ICMPV6_TYPE_NS 135u
#define AMNI_ICMPV6_TYPE_NA 136u
#define AMNI_ICMPV6_ND_HOP_LIMIT 255u
#define AMNI_ICMPV6_PREFIX_MAX 4u
typedef struct{
    amni_ipv6_addr_t prefix;
    uint32_t prefix_len;
    uint32_t valid_sec;
    uint32_t preferred_sec;
    uint32_t in_use;
}amni_icmpv6_prefix_t;
typedef struct{
    amni_icmpv6_prefix_t prefixes[AMNI_ICMPV6_PREFIX_MAX];
    uint64_t ns_sent;
    uint64_t na_sent;
    uint64_t rs_sent;
    uint64_t ra_received;
    uint64_t echo_req_received;
    uint64_t echo_reply_sent;
    uint64_t rejected_hop_limit;
    uint64_t rejected_multicast_target;
    uint64_t rejected_prefix_len;
}amni_icmpv6_ctx_t;
void amni_icmpv6_init(amni_icmpv6_ctx_t* ctx);
int amni_icmpv6_build_ns(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* target, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_icmpv6_build_na(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* target, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_icmpv6_build_rs(amni_icmpv6_ctx_t* ctx, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_icmpv6_parse_ra(amni_icmpv6_ctx_t* ctx, const uint8_t* pkt, uint32_t len, uint8_t hop_limit);
int amni_icmpv6_slaac_add_prefix(amni_icmpv6_ctx_t* ctx, const amni_ipv6_addr_t* prefix, uint32_t prefix_len, uint32_t valid_sec, uint32_t preferred_sec);
int amni_icmpv6_handle_echo(amni_icmpv6_ctx_t* ctx, const uint8_t* req, uint32_t len, uint8_t* reply, uint32_t reply_cap, uint32_t* reply_len);
uint32_t amni_icmpv6_prefix_count(const amni_icmpv6_ctx_t* ctx);
#endif
