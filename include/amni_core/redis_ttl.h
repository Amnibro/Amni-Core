#ifndef AMNI_CORE_REDIS_TTL_H
#define AMNI_CORE_REDIS_TTL_H
#include <stdint.h>
#define AMNI_RDT_MAX_KEYS 32u
typedef struct { uint32_t key; uint32_t expire_at; } amni_rdt_entry_t;
typedef struct { amni_rdt_entry_t entries[AMNI_RDT_MAX_KEYS]; uint32_t n_entries; uint32_t now; uint32_t hits; uint32_t rejected_ttl_expired; } amni_rdt_t;
void amni_rdt_init(amni_rdt_t*);
uint32_t amni_rdt_set(amni_rdt_t*, uint32_t, uint32_t);
uint32_t amni_rdt_advance(amni_rdt_t*, uint32_t);
uint32_t amni_rdt_get(amni_rdt_t*, uint32_t);
#endif
