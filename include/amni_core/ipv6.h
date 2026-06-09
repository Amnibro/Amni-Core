#ifndef AMNI_CORE_IPV6_H
#define AMNI_CORE_IPV6_H
#include <stdint.h>
#define AMNI_IPV6_ADDR_BYTES 16u
#define AMNI_IPV6_STR_MAX 40u
#define AMNI_IPV6_NEIGHBORS_MAX 32u
#define AMNI_IPV6_HEADER_BYTES 40u
#define AMNI_IPV6_MAC_BYTES 6u
#define AMNI_IPV6_NEIGH_INCOMPLETE 0u
#define AMNI_IPV6_NEIGH_REACHABLE  1u
#define AMNI_IPV6_NEIGH_STALE      2u
#define AMNI_IPV6_NEIGH_PROBE      3u
typedef struct{
    uint8_t bytes[AMNI_IPV6_ADDR_BYTES];
}amni_ipv6_addr_t;
typedef struct{
    uint8_t version_tc_fl[4];
    uint8_t payload_len[2];
    uint8_t next_header;
    uint8_t hop_limit;
    amni_ipv6_addr_t src;
    amni_ipv6_addr_t dst;
}amni_ipv6_header_t;
typedef struct{
    amni_ipv6_addr_t ip;
    uint8_t mac[AMNI_IPV6_MAC_BYTES];
    uint32_t state;
    uint64_t last_seen_ms;
    uint32_t in_use;
    uint32_t hits;
}amni_ipv6_neighbor_t;
typedef struct{
    amni_ipv6_neighbor_t entries[AMNI_IPV6_NEIGHBORS_MAX];
    uint32_t count;
    uint64_t now_ms;
    uint64_t lookups;
    uint64_t misses;
    uint64_t adds;
    uint64_t evictions;
    uint64_t parse_ok;
    uint64_t parse_fail;
    uint64_t headers_built;
    uint64_t headers_parsed;
}amni_ipv6_ctx_t;
void amni_ipv6_ctx_init(amni_ipv6_ctx_t* ctx);
int amni_ipv6_parse(amni_ipv6_ctx_t* ctx, const char* str, amni_ipv6_addr_t* out);
int amni_ipv6_format(const amni_ipv6_addr_t* addr, char* out, uint32_t cap);
int amni_ipv6_eq(const amni_ipv6_addr_t* a, const amni_ipv6_addr_t* b);
int amni_ipv6_is_unspecified(const amni_ipv6_addr_t* a);
int amni_ipv6_is_loopback(const amni_ipv6_addr_t* a);
int amni_ipv6_is_multicast(const amni_ipv6_addr_t* a);
int amni_ipv6_is_link_local(const amni_ipv6_addr_t* a);
int amni_ipv6_header_build(const amni_ipv6_addr_t* src, const amni_ipv6_addr_t* dst, uint16_t payload_len, uint8_t next_header, uint8_t hop_limit, uint8_t* out, uint32_t cap, amni_ipv6_ctx_t* ctx);
int amni_ipv6_header_parse(const uint8_t* buf, uint32_t len, amni_ipv6_header_t* out, amni_ipv6_ctx_t* ctx);
int amni_ipv6_neigh_add(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip, const uint8_t mac[6], uint32_t state);
amni_ipv6_neighbor_t* amni_ipv6_neigh_find(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip);
int amni_ipv6_neigh_touch(amni_ipv6_ctx_t* ctx, const amni_ipv6_addr_t* ip, uint32_t state);
void amni_ipv6_tick(amni_ipv6_ctx_t* ctx, uint64_t delta_ms);
#endif
