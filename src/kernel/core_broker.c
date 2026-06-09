#include <string.h>
#include "amni_core/core_broker.h"
#include "amni_core/backend.h"
static int allowed_mmio_reg(uint32_t reg) {
    return reg == 0xC080u || reg == 0xC084u || reg == 0xC088u || reg == 0xC08Cu;
}
void amni_core_broker_init(amni_core_broker_t* b, const uint8_t* key, uint32_t key_len, const uint8_t* salt, uint32_t salt_len, uint64_t now_ms) {
    memset(b, 0, sizeof(*b));
    uint32_t kn = key_len > 64u ? 64u : key_len;
    uint32_t sn = salt_len > 16u ? 16u : salt_len;
    memcpy(b->key, key, kn);
    memcpy(b->salt, salt, sn);
    b->now_ms = now_ms;
}
void amni_core_broker_tick(amni_core_broker_t* b, uint64_t now_ms) {
    b->now_ms = now_ms;
}
void amni_core_broker_issue_ticket(amni_core_broker_t* b, amni_ticket_t* out_ticket, uint32_t op, uint32_t resource, uint64_t ttl_ms, uint64_t nonce, const uint8_t* meta, uint32_t meta_len) {
    amni_ticket_issue(out_ticket, op, resource, b->now_ms, ttl_ms, nonce, meta, meta_len, b->key, 64u, b->salt, 16u);
}
int amni_core_broker_authorize(const amni_core_broker_t* b, const amni_ticket_t* ticket, uint32_t op, uint32_t resource) {
    if (!amni_ticket_verify(ticket, b->now_ms, b->key, 64u, b->salt, 16u)) return 0;
    if (ticket->op != op) return 0;
    if (ticket->resource != resource) return 0;
    return 1;
}
int amni_core_broker_mmio_write(amni_core_broker_t* b, mmio_map_t* mmio, uint32_t reg, uint32_t value, const amni_ticket_t* ticket) {
    if (!allowed_mmio_reg(reg)) return 0;
    if (!amni_core_broker_authorize(b, ticket, AMNI_PRIV_MMIO_WRITE, reg)) return 0;
    amni_backend_mmio_write32(mmio, reg, value);
    return 1;
}
