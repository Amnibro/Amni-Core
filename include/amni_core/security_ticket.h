#ifndef AMNI_CORE_SECURITY_TICKET_H
#define AMNI_CORE_SECURITY_TICKET_H
#include <stdint.h>
#define AMNI_TICKET_SIG_SZ 32u
#define AMNI_TICKET_META_SZ 32u
typedef struct {
    uint32_t op;
    uint32_t resource;
    uint64_t issued_ms;
    uint64_t expiry_ms;
    uint64_t nonce;
    uint8_t enc_meta[AMNI_TICKET_META_SZ];
    uint8_t sig[AMNI_TICKET_SIG_SZ];
} amni_ticket_t;
void amni_ticket_issue(amni_ticket_t* out_ticket, uint32_t op, uint32_t resource, uint64_t now_ms, uint64_t ttl_ms, uint64_t nonce, const uint8_t* meta, uint32_t meta_len, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len);
int amni_ticket_verify(const amni_ticket_t* ticket, uint64_t now_ms, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len);
void amni_ticket_meta_unwrap(const amni_ticket_t* ticket, uint8_t* out_meta, uint32_t out_len, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len);
#endif
