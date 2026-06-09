#include <string.h>
#include "amni_core/security_ticket.h"
static uint64_t mix64(uint64_t x) {
    x ^= x >> 33;
    x *= 0xff51afd7ed558ccdULL;
    x ^= x >> 33;
    x *= 0xc4ceb9fe1a85ec53ULL;
    x ^= x >> 33;
    return x;
}
static void digest32(const uint8_t* data, uint32_t len, const uint8_t* key, uint32_t key_len, uint8_t out[32]) {
    uint64_t h0 = 0xcbf29ce484222325ULL;
    uint64_t h1 = 0x9e3779b97f4a7c15ULL;
    uint64_t h2 = 0x243f6a8885a308d3ULL;
    uint64_t h3 = 0x13198a2e03707344ULL;
    for (uint32_t i = 0; i < key_len; i++) {
        h0 = (h0 ^ key[i]) * 0x100000001b3ULL;
        h1 = (h1 + key[i]) * 0x100000001b3ULL;
        h2 = (h2 ^ (uint64_t)(key[i] + (i & 31u))) * 0x100000001b3ULL;
        h3 = (h3 + ((uint64_t)key[i] << ((i & 7u) * 8u))) * 0x100000001b3ULL;
    }
    for (uint32_t i = 0; i < len; i++) {
        h0 = (h0 ^ data[i]) * 0x100000001b3ULL;
        h1 = (h1 + data[i]) * 0x100000001b3ULL;
        h2 = (h2 ^ (uint64_t)(data[i] + (i & 31u))) * 0x100000001b3ULL;
        h3 = (h3 + ((uint64_t)data[i] << ((i & 7u) * 8u))) * 0x100000001b3ULL;
    }
    h0 = mix64(h0 ^ h2);
    h1 = mix64(h1 ^ h3);
    h2 = mix64(h2 ^ h0);
    h3 = mix64(h3 ^ h1);
    for (uint32_t i = 0; i < 8; i++) {
        out[i] = (uint8_t)((h0 >> (i * 8u)) & 0xFFu);
        out[8u + i] = (uint8_t)((h1 >> (i * 8u)) & 0xFFu);
        out[16u + i] = (uint8_t)((h2 >> (i * 8u)) & 0xFFu);
        out[24u + i] = (uint8_t)((h3 >> (i * 8u)) & 0xFFu);
    }
}
static void keystream(const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len, uint64_t nonce, uint8_t* out, uint32_t n) {
    uint8_t seed[96];
    uint32_t p = 0;
    for (uint32_t i = 0; i < key_len && p < sizeof(seed); i++) seed[p++] = key[i];
    for (uint32_t i = 0; i < salt_len && p < sizeof(seed); i++) seed[p++] = salt[i];
    for (uint32_t i = 0; i < 8u && p < sizeof(seed); i++) seed[p++] = (uint8_t)((nonce >> (i * 8u)) & 0xFFu);
    uint8_t block[32];
    uint32_t done = 0;
    uint32_t ctr = 1;
    while (done < n) {
        uint8_t msg[128];
        uint32_t m = 0;
        for (uint32_t i = 0; i < p; i++) msg[m++] = seed[i];
        msg[m++] = (uint8_t)(ctr & 0xFFu);
        msg[m++] = (uint8_t)((ctr >> 8u) & 0xFFu);
        msg[m++] = (uint8_t)((ctr >> 16u) & 0xFFu);
        msg[m++] = (uint8_t)((ctr >> 24u) & 0xFFu);
        digest32(msg, m, key, key_len, block);
        uint32_t take = (n - done) > 32u ? 32u : (n - done);
        for (uint32_t i = 0; i < take; i++) out[done + i] = block[i];
        done += take;
        ctr++;
    }
}
static void sign_ticket(amni_ticket_t* t, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len) {
    uint8_t buf[96];
    uint32_t p = 0;
    memcpy(buf + p, &t->op, sizeof(t->op)); p += (uint32_t)sizeof(t->op);
    memcpy(buf + p, &t->resource, sizeof(t->resource)); p += (uint32_t)sizeof(t->resource);
    memcpy(buf + p, &t->issued_ms, sizeof(t->issued_ms)); p += (uint32_t)sizeof(t->issued_ms);
    memcpy(buf + p, &t->expiry_ms, sizeof(t->expiry_ms)); p += (uint32_t)sizeof(t->expiry_ms);
    memcpy(buf + p, &t->nonce, sizeof(t->nonce)); p += (uint32_t)sizeof(t->nonce);
    memcpy(buf + p, t->enc_meta, AMNI_TICKET_META_SZ); p += AMNI_TICKET_META_SZ;
    uint8_t tmp[32];
    digest32(buf, p, key, key_len, tmp);
    for (uint32_t i = 0; i < 32u; i++) t->sig[i] = (uint8_t)(tmp[i] ^ (salt_len ? salt[i % salt_len] : 0u));
}
void amni_ticket_issue(amni_ticket_t* out_ticket, uint32_t op, uint32_t resource, uint64_t now_ms, uint64_t ttl_ms, uint64_t nonce, const uint8_t* meta, uint32_t meta_len, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len) {
    memset(out_ticket, 0, sizeof(*out_ticket));
    out_ticket->op = op;
    out_ticket->resource = resource;
    out_ticket->issued_ms = now_ms;
    out_ticket->expiry_ms = now_ms + ttl_ms;
    out_ticket->nonce = nonce;
    uint8_t ks[AMNI_TICKET_META_SZ];
    keystream(key, key_len, salt, salt_len, nonce, ks, AMNI_TICKET_META_SZ);
    for (uint32_t i = 0; i < AMNI_TICKET_META_SZ; i++) {
        uint8_t inb = i < meta_len ? meta[i] : 0u;
        out_ticket->enc_meta[i] = (uint8_t)(inb ^ ks[i]);
    }
    sign_ticket(out_ticket, key, key_len, salt, salt_len);
}
int amni_ticket_verify(const amni_ticket_t* ticket, uint64_t now_ms, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len) {
    if (now_ms > ticket->expiry_ms || now_ms < ticket->issued_ms) return 0;
    amni_ticket_t copy = *ticket;
    sign_ticket(&copy, key, key_len, salt, salt_len);
    uint8_t diff = 0u;
    for (uint32_t i = 0; i < AMNI_TICKET_SIG_SZ; i++) diff |= (uint8_t)(copy.sig[i] ^ ticket->sig[i]);
    return diff == 0u;
}
void amni_ticket_meta_unwrap(const amni_ticket_t* ticket, uint8_t* out_meta, uint32_t out_len, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len) {
    uint8_t ks[AMNI_TICKET_META_SZ];
    keystream(key, key_len, salt, salt_len, ticket->nonce, ks, AMNI_TICKET_META_SZ);
    uint32_t n = out_len > AMNI_TICKET_META_SZ ? AMNI_TICKET_META_SZ : out_len;
    for (uint32_t i = 0; i < n; i++) out_meta[i] = (uint8_t)(ticket->enc_meta[i] ^ ks[i]);
}
