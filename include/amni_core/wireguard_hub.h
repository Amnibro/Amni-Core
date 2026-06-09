#ifndef AMNI_CORE_WIREGUARD_HUB_H
#define AMNI_CORE_WIREGUARD_HUB_H
#include <stdint.h>
#define AMNI_WGHUB_MAX_PEERS 16u
#define AMNI_WGHUB_MAX_PREFIXES 16u
typedef struct { uint32_t pubkey; uint32_t prefixes[AMNI_WGHUB_MAX_PREFIXES]; uint32_t masks[AMNI_WGHUB_MAX_PREFIXES]; uint32_t n_prefixes; } amni_wghub_peer_t;
typedef struct { amni_wghub_peer_t peers[AMNI_WGHUB_MAX_PEERS]; uint32_t n_peers; uint32_t forwards; uint32_t rejected_not_allowed; } amni_wghub_t;
void amni_wghub_init(amni_wghub_t*);
uint32_t amni_wghub_add_peer(amni_wghub_t*, uint32_t);
uint32_t amni_wghub_add_prefix(amni_wghub_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_wghub_forward(amni_wghub_t*, uint32_t, uint32_t);
#endif
