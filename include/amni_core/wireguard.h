#ifndef AMNI_CORE_WIREGUARD_H
#define AMNI_CORE_WIREGUARD_H
#include <stdint.h>
#include "amni_core/ipv6.h"
#define AMNI_WG_PEERS_MAX 8u
#define AMNI_WG_PUBKEY_BYTES 32u
#define AMNI_WG_PSK_BYTES 32u
#define AMNI_WG_ALLOWED_IPS_MAX 4u
typedef struct{
    amni_ipv6_addr_t prefix;
    uint32_t prefix_len;
    uint32_t in_use;
}amni_wg_allowed_ip_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint8_t pubkey[AMNI_WG_PUBKEY_BYTES];
    uint8_t psk[AMNI_WG_PSK_BYTES];
    uint32_t has_psk;
    amni_wg_allowed_ip_t allowed[AMNI_WG_ALLOWED_IPS_MAX];
    uint64_t last_handshake_ms;
    uint64_t last_counter;
    uint64_t rx_bytes;
    uint64_t tx_bytes;
}amni_wg_peer_t;
typedef struct{
    amni_wg_peer_t peers[AMNI_WG_PEERS_MAX];
    uint32_t next_id;
    uint64_t now_ms;
    uint8_t local_pubkey[AMNI_WG_PUBKEY_BYTES];
    uint64_t handshakes_ok;
    uint64_t rejected_unknown_peer;
    uint64_t rejected_replay;
    uint64_t rejected_allowed_ip;
}amni_wg_ctx_t;
void amni_wg_init(amni_wg_ctx_t* ctx, const uint8_t local_pubkey[32]);
uint32_t amni_wg_peer_add(amni_wg_ctx_t* ctx, const uint8_t pubkey[32], const uint8_t* psk, uint32_t psk_len);
int amni_wg_peer_allow(amni_wg_ctx_t* ctx, uint32_t id, const amni_ipv6_addr_t* prefix, uint32_t prefix_len);
int amni_wg_handshake(amni_wg_ctx_t* ctx, const uint8_t peer_pubkey[32], uint64_t counter);
int amni_wg_rx(amni_wg_ctx_t* ctx, uint32_t peer_id, const amni_ipv6_addr_t* src, uint32_t bytes);
int amni_wg_tx(amni_wg_ctx_t* ctx, uint32_t peer_id, const amni_ipv6_addr_t* dst, uint32_t bytes);
uint32_t amni_wg_peer_count(const amni_wg_ctx_t* ctx);
#endif
