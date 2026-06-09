#ifndef AMNI_CORE_VPN_H
#define AMNI_CORE_VPN_H
#include <stdint.h>
#define AMNI_VPN_MAX 4u
#define AMNI_VPN_NAME_MAX 32u
#define AMNI_VPN_ENDPOINT_MAX 64u
typedef enum{
    AMNI_VPN_DOWN=0,
    AMNI_VPN_CONNECTING=1,
    AMNI_VPN_UP=2
}amni_vpn_state_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char name[AMNI_VPN_NAME_MAX];
    char endpoint[AMNI_VPN_ENDPOINT_MAX];
    amni_vpn_state_t state;
    uint64_t bytes_rx;
    uint64_t bytes_tx;
}amni_vpn_tunnel_t;
typedef struct{
    amni_vpn_tunnel_t tunnels[AMNI_VPN_MAX];
    uint32_t next_id;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t rejected_already_up;
    uint64_t rejected_already_down;
    uint64_t rejected_unknown;
}amni_vpn_ctx_t;
void amni_vpn_init(amni_vpn_ctx_t* ctx);
uint32_t amni_vpn_add(amni_vpn_ctx_t* ctx, const char* name, const char* endpoint);
int amni_vpn_connect(amni_vpn_ctx_t* ctx, uint32_t id);
int amni_vpn_disconnect(amni_vpn_ctx_t* ctx, uint32_t id);
int amni_vpn_traffic(amni_vpn_ctx_t* ctx, uint32_t id, uint64_t rx, uint64_t tx);
amni_vpn_tunnel_t* amni_vpn_find(amni_vpn_ctx_t* ctx, uint32_t id);
#endif
