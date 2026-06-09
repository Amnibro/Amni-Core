#include <string.h>
#include "amni_core/udp.h"
static void wr16be(uint8_t* b, uint16_t v){b[0]=(uint8_t)(v>>8);b[1]=(uint8_t)(v&0xFFu);}
static uint16_t rd16be(const uint8_t* b){return (uint16_t)(((uint16_t)b[0]<<8)|b[1]);}
void amni_udp_init(amni_udp_ctx_t* ctx){
    if(!ctx)return;
    memset(ctx,0,sizeof(*ctx));
    ctx->next_id=1u;
}
uint32_t amni_udp_bind(amni_udp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port){
    if(!ctx)return 0u;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++)if(ctx->socks[i].active&&ctx->socks[i].local_port==local_port&&ctx->socks[i].local_ip==local_ip)return 0u;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++){
        if(!ctx->socks[i].active){
            amni_udp_sock_t* s=&ctx->socks[i];
            memset(s,0,sizeof(*s));
            s->id=ctx->next_id++;
            s->local_ip=local_ip;
            s->local_port=local_port;
            s->active=1u;
            return s->id;
        }
    }
    return 0u;
}
int amni_udp_close(amni_udp_ctx_t* ctx, uint32_t sock_id){
    if(!ctx)return 0;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++){
        if(ctx->socks[i].id==sock_id&&ctx->socks[i].active){
            ctx->socks[i].active=0u;
            return 1;
        }
    }
    return 0;
}
int amni_udp_build(const amni_udp_hdr_t* h, const uint8_t* payload, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len){
    if(!h||!out||!out_len||out_cap<AMNI_UDP_HDR_LEN+plen)return 0;
    wr16be(out,h->src_port);
    wr16be(out+2,h->dst_port);
    wr16be(out+4,(uint16_t)(AMNI_UDP_HDR_LEN+plen));
    wr16be(out+6,h->checksum);
    if(payload&&plen>0u)memcpy(out+AMNI_UDP_HDR_LEN,payload,plen);
    *out_len=AMNI_UDP_HDR_LEN+plen;
    return 1;
}
int amni_udp_parse(const uint8_t* buf, uint32_t buf_len, amni_udp_hdr_t* out_h, const uint8_t** out_payload, uint32_t* out_plen){
    if(!buf||buf_len<AMNI_UDP_HDR_LEN||!out_h)return 0;
    out_h->src_port=rd16be(buf);
    out_h->dst_port=rd16be(buf+2);
    out_h->length=rd16be(buf+4);
    out_h->checksum=rd16be(buf+6);
    if(out_h->length<AMNI_UDP_HDR_LEN||out_h->length>buf_len)return 0;
    if(out_payload)*out_payload=buf+AMNI_UDP_HDR_LEN;
    if(out_plen)*out_plen=out_h->length-AMNI_UDP_HDR_LEN;
    return 1;
}
uint16_t amni_udp_checksum(uint32_t src_ip, uint32_t dst_ip, const uint8_t* udp_segment, uint32_t udp_len){
    if(!udp_segment||udp_len<AMNI_UDP_HDR_LEN)return 0u;
    uint32_t sum=0u;
    sum+=(src_ip>>16)&0xFFFFu;
    sum+=src_ip&0xFFFFu;
    sum+=(dst_ip>>16)&0xFFFFu;
    sum+=dst_ip&0xFFFFu;
    sum+=0x0011u;
    sum+=udp_len&0xFFFFu;
    for(uint32_t i=0;i+1<udp_len;i+=2u){
        if(i==6u)continue;
        sum+=((uint32_t)udp_segment[i]<<8)|udp_segment[i+1];
    }
    if(udp_len&1u)sum+=((uint32_t)udp_segment[udp_len-1])<<8;
    while(sum>>16)sum=(sum&0xFFFFu)+(sum>>16);
    uint16_t cs=(uint16_t)(~sum&0xFFFFu);
    return (cs==0u)?0xFFFFu:cs;
}
int amni_udp_input(amni_udp_ctx_t* ctx, uint32_t src_ip, uint32_t dst_ip, const uint8_t* segment, uint32_t seg_len){
    if(!ctx||!segment)return 0;
    amni_udp_hdr_t h;
    const uint8_t* payload=0;
    uint32_t plen=0u;
    if(!amni_udp_parse(segment,seg_len,&h,&payload,&plen)){ctx->drops++;return 0;}
    (void)dst_ip;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++){
        amni_udp_sock_t* s=&ctx->socks[i];
        if(s->active&&s->local_port==h.dst_port&&(s->local_ip==0u||s->local_ip==dst_ip)){
            if(plen>AMNI_UDP_BUF_SIZE){ctx->drops++;return 0;}
            memcpy(s->rx_buf,payload,plen);
            s->rx_len=plen;
            s->rx_src_ip=src_ip;
            s->rx_src_port=h.src_port;
            ctx->rx_packets++;
            return 1;
        }
    }
    ctx->drops++;
    return 0;
}
int amni_udp_recv(amni_udp_ctx_t* ctx, uint32_t sock_id, uint8_t* buf, uint32_t buf_len, uint32_t* out_src_ip, uint16_t* out_src_port){
    if(!ctx||!buf)return 0;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++){
        amni_udp_sock_t* s=&ctx->socks[i];
        if(s->id==sock_id&&s->active&&s->rx_len>0u){
            uint32_t n=(s->rx_len<buf_len)?s->rx_len:buf_len;
            memcpy(buf,s->rx_buf,n);
            if(out_src_ip)*out_src_ip=s->rx_src_ip;
            if(out_src_port)*out_src_port=s->rx_src_port;
            s->rx_len=0u;
            return (int)n;
        }
    }
    return 0;
}
int amni_udp_sendto(amni_udp_ctx_t* ctx, uint32_t sock_id, uint32_t dst_ip, uint16_t dst_port, const uint8_t* data, uint32_t dlen, uint8_t* out_segment, uint32_t out_cap, uint32_t* out_len){
    if(!ctx||!data||!out_segment||!out_len)return 0;
    amni_udp_sock_t* sock=0;
    for(uint32_t i=0;i<AMNI_UDP_MAX_SOCKETS;i++)if(ctx->socks[i].id==sock_id&&ctx->socks[i].active){sock=&ctx->socks[i];break;}
    if(!sock)return 0;
    amni_udp_hdr_t h={sock->local_port,dst_port,0u,0u};
    if(!amni_udp_build(&h,data,dlen,out_segment,out_cap,out_len))return 0;
    uint16_t cs=amni_udp_checksum(sock->local_ip,dst_ip,out_segment,*out_len);
    out_segment[6]=(uint8_t)(cs>>8);out_segment[7]=(uint8_t)(cs&0xFFu);
    ctx->tx_packets++;
    return 1;
}
