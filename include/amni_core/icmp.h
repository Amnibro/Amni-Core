#ifndef AMNI_CORE_ICMP_H
#define AMNI_CORE_ICMP_H
#include <stdint.h>
#define AMNI_ICMP_ECHO_REPLY 0u
#define AMNI_ICMP_DEST_UNREACH 3u
#define AMNI_ICMP_ECHO_REQUEST 8u
#define AMNI_ICMP_TIME_EXCEEDED 11u
#define AMNI_ICMP_HDR_LEN 8u
typedef struct{
    uint8_t type;
    uint8_t code;
    uint16_t checksum;
    uint16_t id;
    uint16_t seq;
}amni_icmp_hdr_t;
uint16_t amni_icmp_checksum(const uint8_t* buf, uint32_t len);
int amni_icmp_build_echo(uint16_t id, uint16_t seq, const uint8_t* payload, uint32_t plen, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
int amni_icmp_parse(const uint8_t* buf, uint32_t buf_len, amni_icmp_hdr_t* out_h, const uint8_t** out_payload, uint32_t* out_plen);
int amni_icmp_make_reply(const uint8_t* request, uint32_t req_len, uint8_t* out, uint32_t out_cap, uint32_t* out_len);
#endif
