#include <string.h>
#include "amni_core/dhcp.h"
void amni_dhcp_init(amni_dhcp_t* d, const uint8_t mac[6], uint32_t initial_xid){
    if(!d)return;
    memset(d,0,sizeof(*d));
    if(mac)memcpy(d->mac,mac,6);
    d->xid=initial_xid?initial_xid:0xA1B2C3D4u;
    d->state=AMNI_DHCP_STATE_INIT;
}
int amni_dhcp_start(amni_dhcp_t* d){
    if(!d)return 0;
    d->state=AMNI_DHCP_STATE_SELECTING;
    d->retries=0u;
    d->discovers_sent++;
    return 1;
}
int amni_dhcp_handle(amni_dhcp_t* d, const amni_dhcp_packet_t* pkt){
    if(!d||!pkt||pkt->xid!=d->xid)return 0;
    if(pkt->msg_type==AMNI_DHCP_MSG_OFFER&&d->state==AMNI_DHCP_STATE_SELECTING){
        d->offered_ip=pkt->yiaddr;
        d->server_ip=pkt->server_ip;
        d->subnet_mask=pkt->subnet_mask;
        d->router_ip=pkt->router_ip;
        d->dns_ip=pkt->dns_ip;
        d->lease_seconds=pkt->lease_seconds;
        d->state=AMNI_DHCP_STATE_REQUESTING;
        d->retries=0u;
        d->offers_recv++;
        d->requests_sent++;
        return 1;
    }
    if(pkt->msg_type==AMNI_DHCP_MSG_ACK&&(d->state==AMNI_DHCP_STATE_REQUESTING||d->state==AMNI_DHCP_STATE_RENEWING||d->state==AMNI_DHCP_STATE_REBINDING)){
        d->bound_ip=pkt->yiaddr?pkt->yiaddr:d->offered_ip;
        if(pkt->subnet_mask)d->subnet_mask=pkt->subnet_mask;
        if(pkt->router_ip)d->router_ip=pkt->router_ip;
        if(pkt->dns_ip)d->dns_ip=pkt->dns_ip;
        if(pkt->lease_seconds)d->lease_seconds=pkt->lease_seconds;
        d->state=AMNI_DHCP_STATE_BOUND;
        d->bound_at_ms=d->now_ms;
        d->retries=0u;
        d->acks_recv++;
        return 1;
    }
    if(pkt->msg_type==AMNI_DHCP_MSG_NAK){
        d->state=AMNI_DHCP_STATE_INIT;
        d->bound_ip=0u;
        d->offered_ip=0u;
        d->naks_recv++;
        return 1;
    }
    return 0;
}
int amni_dhcp_tick(amni_dhcp_t* d, uint64_t delta_ms){
    if(!d)return 0;
    d->now_ms+=delta_ms;
    if(d->state==AMNI_DHCP_STATE_SELECTING||d->state==AMNI_DHCP_STATE_REQUESTING){
        d->retries++;
        if(d->retries>AMNI_DHCP_RETRY_MAX){d->state=AMNI_DHCP_STATE_FAILED;d->timeouts++;return 0;}
        if(d->state==AMNI_DHCP_STATE_SELECTING)d->discovers_sent++;
        else d->requests_sent++;
        return 1;
    }
    if(d->state==AMNI_DHCP_STATE_BOUND&&d->lease_seconds){
        uint64_t elapsed_s=(d->now_ms-d->bound_at_ms)/1000ull;
        if(elapsed_s>=(uint64_t)d->lease_seconds*7ull/8ull){
            d->state=AMNI_DHCP_STATE_REBINDING;
            d->requests_sent++;
        }else if(elapsed_s>=(uint64_t)d->lease_seconds/2ull){
            d->state=AMNI_DHCP_STATE_RENEWING;
            d->requests_sent++;
        }
    }
    return 1;
}
int amni_dhcp_release(amni_dhcp_t* d){
    if(!d||d->state!=AMNI_DHCP_STATE_BOUND)return 0;
    d->state=AMNI_DHCP_STATE_INIT;
    d->bound_ip=0u;
    d->offered_ip=0u;
    return 1;
}
uint32_t amni_dhcp_state(const amni_dhcp_t* d){return d?d->state:AMNI_DHCP_STATE_INIT;}
uint32_t amni_dhcp_lease_remaining(const amni_dhcp_t* d){
    if(!d||d->state!=AMNI_DHCP_STATE_BOUND||!d->lease_seconds)return 0u;
    uint64_t elapsed_s=(d->now_ms-d->bound_at_ms)/1000ull;
    return elapsed_s>=d->lease_seconds?0u:(uint32_t)(d->lease_seconds-elapsed_s);
}
