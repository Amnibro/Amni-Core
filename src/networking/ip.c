#include <string.h>
#include "amni_core/ip.h"

uint16_t amni_ip_checksum(const uint8_t* data, uint32_t len) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i + 1 < len; i += 2)
        sum += ((uint32_t)data[i] << 8) | data[i + 1];
    if (len & 1)
        sum += (uint32_t)data[len - 1] << 8;
    while (sum >> 16)
        sum = (sum & 0xFFFF) + (sum >> 16);
    return (uint16_t)~sum;
}

int amni_ip_build(amni_ip_packet_t* pkt, uint32_t src, uint32_t dst,
                  uint8_t proto, const uint8_t* payload, uint32_t len) {
    if (!pkt || len > AMNI_IP_MAX_PACKET - AMNI_IP_HEADER_MIN) return 0;
    memset(pkt, 0, sizeof(*pkt));

    pkt->header.src_ip = src;
    pkt->header.dst_ip = dst;
    pkt->header.protocol = proto;
    pkt->header.ttl = 64;
    pkt->header.total_len = (uint16_t)(AMNI_IP_HEADER_MIN + len);
    pkt->header.id = 0;

    if (payload && len > 0) {
        memcpy(pkt->payload, payload, len);
        pkt->payload_len = len;
    }

    /* Compute checksum over header */
    uint8_t hdr_bytes[AMNI_IP_HEADER_MIN];
    hdr_bytes[0] = 0x45; /* version=4, IHL=5 */
    hdr_bytes[1] = 0;    /* TOS */
    hdr_bytes[2] = (uint8_t)(pkt->header.total_len >> 8);
    hdr_bytes[3] = (uint8_t)(pkt->header.total_len);
    hdr_bytes[4] = 0; hdr_bytes[5] = 0; /* ID */
    hdr_bytes[6] = 0; hdr_bytes[7] = 0; /* flags/frag */
    hdr_bytes[8] = pkt->header.ttl;
    hdr_bytes[9] = proto;
    hdr_bytes[10] = 0; hdr_bytes[11] = 0; /* checksum placeholder */
    hdr_bytes[12] = (uint8_t)(src >> 24); hdr_bytes[13] = (uint8_t)(src >> 16);
    hdr_bytes[14] = (uint8_t)(src >> 8);  hdr_bytes[15] = (uint8_t)src;
    hdr_bytes[16] = (uint8_t)(dst >> 24); hdr_bytes[17] = (uint8_t)(dst >> 16);
    hdr_bytes[18] = (uint8_t)(dst >> 8);  hdr_bytes[19] = (uint8_t)dst;

    pkt->header.checksum = amni_ip_checksum(hdr_bytes, AMNI_IP_HEADER_MIN);
    return 1;
}

int amni_ip_parse(const uint8_t* data, uint32_t len, amni_ip_packet_t* out) {
    if (!data || !out || len < AMNI_IP_HEADER_MIN) return 0;
    memset(out, 0, sizeof(*out));

    if ((data[0] >> 4) != 4) return 0; /* must be IPv4 */
    uint32_t ihl = (data[0] & 0x0F) * 4;
    if (ihl < AMNI_IP_HEADER_MIN || ihl > len) return 0;

    out->header.total_len = ((uint16_t)data[2] << 8) | data[3];
    out->header.ttl = data[8];
    out->header.protocol = data[9];
    out->header.checksum = ((uint16_t)data[10] << 8) | data[11];
    out->header.src_ip = ((uint32_t)data[12] << 24) | ((uint32_t)data[13] << 16) |
                         ((uint32_t)data[14] << 8) | data[15];
    out->header.dst_ip = ((uint32_t)data[16] << 24) | ((uint32_t)data[17] << 16) |
                         ((uint32_t)data[18] << 8) | data[19];

    uint32_t payload_len = len - ihl;
    if (payload_len > sizeof(out->payload)) payload_len = sizeof(out->payload);
    if (payload_len > 0) memcpy(out->payload, data + ihl, payload_len);
    out->payload_len = payload_len;

    return 1;
}
