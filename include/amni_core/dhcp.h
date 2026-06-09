#ifndef AMNI_CORE_DHCP_H
#define AMNI_CORE_DHCP_H
#include <stdint.h>
#define AMNI_DHCP_STATE_INIT       0u
#define AMNI_DHCP_STATE_SELECTING  1u
#define AMNI_DHCP_STATE_REQUESTING 2u
#define AMNI_DHCP_STATE_BOUND      3u
#define AMNI_DHCP_STATE_RENEWING   4u
#define AMNI_DHCP_STATE_REBINDING  5u
#define AMNI_DHCP_STATE_FAILED     6u
#define AMNI_DHCP_MSG_DISCOVER 1u
#define AMNI_DHCP_MSG_OFFER    2u
#define AMNI_DHCP_MSG_REQUEST  3u
#define AMNI_DHCP_MSG_DECLINE  4u
#define AMNI_DHCP_MSG_ACK      5u
#define AMNI_DHCP_MSG_NAK      6u
#define AMNI_DHCP_MSG_RELEASE  7u
#define AMNI_DHCP_OPT_SUBNET   1u
#define AMNI_DHCP_OPT_ROUTER   3u
#define AMNI_DHCP_OPT_DNS      6u
#define AMNI_DHCP_OPT_LEASE    51u
#define AMNI_DHCP_OPT_MSGTYPE  53u
#define AMNI_DHCP_OPT_SERVER   54u
#define AMNI_DHCP_OPT_END      255u
#define AMNI_DHCP_RETRY_MAX 4u
typedef struct{
    uint8_t mac[6];
    uint32_t xid;
    uint32_t state;
    uint32_t offered_ip;
    uint32_t bound_ip;
    uint32_t subnet_mask;
    uint32_t router_ip;
    uint32_t dns_ip;
    uint32_t server_ip;
    uint32_t lease_seconds;
    uint64_t bound_at_ms;
    uint64_t now_ms;
    uint32_t retries;
    uint64_t discovers_sent;
    uint64_t offers_recv;
    uint64_t requests_sent;
    uint64_t acks_recv;
    uint64_t naks_recv;
    uint64_t timeouts;
}amni_dhcp_t;
typedef struct{
    uint32_t msg_type;
    uint32_t xid;
    uint32_t yiaddr;
    uint32_t server_ip;
    uint32_t subnet_mask;
    uint32_t router_ip;
    uint32_t dns_ip;
    uint32_t lease_seconds;
}amni_dhcp_packet_t;
void amni_dhcp_init(amni_dhcp_t* d, const uint8_t mac[6], uint32_t initial_xid);
int amni_dhcp_start(amni_dhcp_t* d);
int amni_dhcp_handle(amni_dhcp_t* d, const amni_dhcp_packet_t* pkt);
int amni_dhcp_tick(amni_dhcp_t* d, uint64_t delta_ms);
int amni_dhcp_release(amni_dhcp_t* d);
uint32_t amni_dhcp_state(const amni_dhcp_t* d);
uint32_t amni_dhcp_lease_remaining(const amni_dhcp_t* d);
#endif
