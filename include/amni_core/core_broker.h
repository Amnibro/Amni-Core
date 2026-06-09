#ifndef AMNI_CORE_CORE_BROKER_H
#define AMNI_CORE_CORE_BROKER_H
#include <stdint.h>
#include "mmio.h"
#include "security_ticket.h"
#define AMNI_PRIV_MMIO_WRITE 1u
typedef struct {
    uint8_t key[64];
    uint8_t salt[16];
    uint64_t now_ms;
} amni_core_broker_t;
void amni_core_broker_init(amni_core_broker_t* b, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len, uint64_t now_ms);
void amni_core_broker_tick(amni_core_broker_t* b, uint64_t now_ms);
void amni_core_broker_issue_ticket(amni_core_broker_t* b, amni_ticket_t* out_ticket, uint32_t op, uint32_t resource, uint64_t ttl_ms, uint64_t nonce, const uint8_t* meta, uint32_t meta_len);
int amni_core_broker_authorize(const amni_core_broker_t* b, const amni_ticket_t* ticket, uint32_t op, uint32_t resource);
int amni_core_broker_mmio_write(amni_core_broker_t* b, mmio_map_t* mmio, uint32_t reg, uint32_t value, const amni_ticket_t* ticket);
#endif
