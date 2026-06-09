#include <string.h>
#include "amni_core/dns.h"

void amni_dns_init(amni_dns_ctx_t* ctx, uint32_t server_ip) {
    memset(ctx, 0, sizeof(*ctx));
    ctx->server_ip = server_ip;
    ctx->next_txid = 1;
}

int amni_dns_cache_insert(amni_dns_ctx_t* ctx, const char* name,
                          uint32_t ip, uint32_t ttl, uint64_t ts) {
    if (!ctx || !name) return 0;

    /* Update existing */
    for (uint32_t i = 0; i < AMNI_DNS_MAX_CACHE; i++) {
        if (ctx->cache[i].valid &&
            strncmp(ctx->cache[i].name, name, AMNI_DNS_NAME_LEN) == 0) {
            ctx->cache[i].ip = ip;
            ctx->cache[i].ttl = ttl;
            ctx->cache[i].timestamp = ts;
            return 1;
        }
    }

    if (ctx->cache_count >= AMNI_DNS_MAX_CACHE) return 0;
    for (uint32_t i = 0; i < AMNI_DNS_MAX_CACHE; i++) {
        if (!ctx->cache[i].valid) {
            strncpy(ctx->cache[i].name, name, AMNI_DNS_NAME_LEN - 1);
            ctx->cache[i].name[AMNI_DNS_NAME_LEN - 1] = '\0';
            ctx->cache[i].ip = ip;
            ctx->cache[i].ttl = ttl;
            ctx->cache[i].timestamp = ts;
            ctx->cache[i].valid = 1;
            ctx->cache_count++;
            return 1;
        }
    }
    return 0;
}

int amni_dns_cache_lookup(amni_dns_ctx_t* ctx, const char* name, uint32_t* ip_out) {
    if (!ctx || !name || !ip_out) return 0;
    for (uint32_t i = 0; i < AMNI_DNS_MAX_CACHE; i++) {
        if (ctx->cache[i].valid &&
            strncmp(ctx->cache[i].name, name, AMNI_DNS_NAME_LEN) == 0) {
            *ip_out = ctx->cache[i].ip;
            return 1;
        }
    }
    return 0;
}

int amni_dns_build_query(amni_dns_ctx_t* ctx, const char* name,
                         uint8_t* buf, uint32_t buf_size, uint32_t* out_len) {
    if (!ctx || !name || !buf || !out_len || buf_size < 32) return 0;

    uint16_t txid = ctx->next_txid++;
    uint32_t pos = 0;

    /* DNS header (12 bytes) */
    buf[pos++] = (uint8_t)(txid >> 8);
    buf[pos++] = (uint8_t)txid;
    buf[pos++] = 0x01; buf[pos++] = 0x00; /* flags: standard query, RD=1 */
    buf[pos++] = 0x00; buf[pos++] = 0x01; /* QDCOUNT=1 */
    buf[pos++] = 0x00; buf[pos++] = 0x00; /* ANCOUNT=0 */
    buf[pos++] = 0x00; buf[pos++] = 0x00; /* NSCOUNT=0 */
    buf[pos++] = 0x00; buf[pos++] = 0x00; /* ARCOUNT=0 */

    /* Question: encode name as labels */
    const char* p = name;
    while (*p) {
        const char* dot = p;
        while (*dot && *dot != '.') dot++;
        uint8_t label_len = (uint8_t)(dot - p);
        if (pos + 1 + label_len >= buf_size) return 0;
        buf[pos++] = label_len;
        memcpy(buf + pos, p, label_len);
        pos += label_len;
        p = *dot ? dot + 1 : dot;
    }
    buf[pos++] = 0; /* root label */

    /* QTYPE=A, QCLASS=IN */
    if (pos + 4 > buf_size) return 0;
    buf[pos++] = 0x00; buf[pos++] = 0x01; /* TYPE A */
    buf[pos++] = 0x00; buf[pos++] = 0x01; /* CLASS IN */

    *out_len = pos;
    return 1;
}

int amni_dns_parse_response(amni_dns_ctx_t* ctx, const uint8_t* data, uint32_t len,
                            uint32_t* ip_out) {
    if (!ctx || !data || !ip_out || len < 12) return 0;

    uint16_t flags = ((uint16_t)data[2] << 8) | data[3];
    if (!(flags & 0x8000)) return 0; /* not a response */

    uint16_t ancount = ((uint16_t)data[6] << 8) | data[7];
    if (ancount == 0) return 0;

    /* Skip header + question section (simplified: look for A record in answers) */
    /* For simulation, we expect a well-formed response with IP at known offset */
    /* Scan for TYPE A (0x0001) answer */
    uint32_t pos = 12;

    /* Skip question */
    while (pos < len && data[pos] != 0) {
        if (data[pos] & 0xC0) { pos += 2; break; } /* pointer */
        pos += data[pos] + 1;
    }
    if (pos < len && data[pos] == 0) pos++; /* root label */
    pos += 4; /* QTYPE + QCLASS */

    /* Parse first answer */
    if (pos + 12 > len) return 0;

    /* Skip name (may be pointer) */
    if (data[pos] & 0xC0) pos += 2;
    else { while (pos < len && data[pos] != 0) pos += data[pos] + 1; pos++; }

    if (pos + 10 > len) return 0;
    uint16_t rtype = ((uint16_t)data[pos] << 8) | data[pos + 1];
    uint16_t rdlen = ((uint16_t)data[pos + 8] << 8) | data[pos + 9];
    pos += 10;

    if (rtype == AMNI_DNS_TYPE_A && rdlen == 4 && pos + 4 <= len) {
        *ip_out = ((uint32_t)data[pos] << 24) | ((uint32_t)data[pos+1] << 16) |
                  ((uint32_t)data[pos+2] << 8) | data[pos+3];
        return 1;
    }
    return 0;
}

void amni_dns_cache_expire(amni_dns_ctx_t* ctx, uint64_t current_time) {
    if (!ctx) return;
    for (uint32_t i = 0; i < AMNI_DNS_MAX_CACHE; i++) {
        if (ctx->cache[i].valid &&
            current_time - ctx->cache[i].timestamp > ctx->cache[i].ttl) {
            ctx->cache[i].valid = 0;
            ctx->cache_count--;
        }
    }
}
