#ifndef AMNI_CORE_HAZELCAST_H
#define AMNI_CORE_HAZELCAST_H
#include <stdint.h>
#define AMNI_HZ_MAX_ENTRIES 32u
typedef struct { uint32_t key; uint32_t server_version; uint32_t near_version; } amni_hz_entry_t;
typedef struct { amni_hz_entry_t entries[AMNI_HZ_MAX_ENTRIES]; uint32_t n_entries; uint32_t served_near; uint32_t rejected_stale_near_cache; } amni_hz_t;
void amni_hz_init(amni_hz_t*);
uint32_t amni_hz_put(amni_hz_t*, uint32_t, uint32_t);
uint32_t amni_hz_invalidate_server(amni_hz_t*, uint32_t);
uint32_t amni_hz_near_get(amni_hz_t*, uint32_t);
#endif
