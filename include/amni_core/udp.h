#ifndef AMNI_CORE_UDP_H
#define AMNI_CORE_UDP_H
#include <stdint.h>
#define AMNI_UDP_HDR_LEN 8u
#define AMNI_UDP_MAX_SOCKETS 32u
#define AMNI_UDP_BUF_SIZE 2048u
typedef struct{
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t length;
    uint16_t checksum;
}amni_udp_hdr_t;
typedef struct{
    uint32_t id;
    uint16_t local_port;
    uint32_t local_ip;
    uint8_t  rx_buf[AMNI_UDP_BUF_SIZE];
    uint32_t rx_len;
    uint32_t rx_src_ip;
    uint16_t rx_src_port;
    uint8_t  active;
}amni_udp_sock_t;
typedef struct{
    amni_udp_sock_t socks[AMNI_UDP_MAX_SOCKETS];
    uint32_t next_id;
    uint64_t rx_packets;
    uint64_t tx_packets;
    uint64_t drops;
}amni_udp_ctx_t;
void amni_udp_init(amni_udp_ctx_t* ctx);
uint32_t amni_udp_bind(amni_udp_ctx_t* ctx, uint32_t local_ip, uint16_t local_port);
int amni_udp_close(amni_udp_ctx_t* ctx, uint32_t sock_id);
int amni_udp_build(const amni_udp_hdr_t* h, const uint8_t* payload, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_udp_parse(const uint8_t* buf, uint32_t buf_len, amni_udp_hdr_t* out_h, const uint8_t** out_payload, uint32_t* out_plen);
uint16_t amni_udp_checksum(uint32_t src_ip, uint32_t dst_ip, const uint8_t* udp_segment, uint32_t udp_len);
int amni_udp_input(amni_udp_ctx_t* ctx, uint32_t src_ip, uint32_t dst_ip, const uint8_t* segment, uint32_t seg_len);
int amni_udp_recv(amni_udp_ctx_t* ctx, uint32_t sock_id, uint8_t* buf, uint32_t buf_len, uint32_t* out_src_ip, uint16_t* out_src_port);
int amni_udp_sendto(amni_udp_ctx_t* ctx, uint32_t sock_id, uint32_t dst_ip, uint16_t dst_port, const uint8_t* data, uint32_t dlen, uint8_t* out_segment, uint32_t out_cap, uint32_t* out_len);
#endif
