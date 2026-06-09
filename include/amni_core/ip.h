#ifndef AMNI_CORE_IP_H
#define AMNI_CORE_IP_H
#include <stdint.h>

#define AMNI_IP_MAX_PACKET 1500u
#define AMNI_IP_HEADER_MIN 20u

/* IP protocols */
#define AMNI_IPPROTO_ICMP   1u
#define AMNI_IPPROTO_TCP    6u
#define AMNI_IPPROTO_UDP    17u

/* IP header (simplified) */
typedef struct {
    uint32_t src_ip;
    uint32_t dst_ip;
    uint8_t  protocol;
    uint8_t  ttl;
    uint16_t total_len;
    uint16_t id;
    uint16_t checksum;
} amni_ip_header_t;

/* IP packet */
typedef struct {
    amni_ip_header_t header;
    uint8_t payload[AMNI_IP_MAX_PACKET - AMNI_IP_HEADER_MIN];
    uint32_t payload_len;
} amni_ip_packet_t;

int amni_ip_build(amni_ip_packet_t* pkt, uint32_t src, uint32_t dst,
                  uint8_t proto, const uint8_t* payload, uint32_t len);
int amni_ip_parse(const uint8_t* data, uint32_t len, amni_ip_packet_t* out);
uint16_t amni_ip_checksum(const uint8_t* data, uint32_t len);

#endif
