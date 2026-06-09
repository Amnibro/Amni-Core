#include <string.h>
#include "amni_core/arp.h"

void amni_arp_init(amni_arp_cache_t* cache) {
    memset(cache, 0, sizeof(*cache));
}

int amni_arp_insert(amni_arp_cache_t* cache, uint32_t ip, const uint8_t mac[6], uint64_t ts) {
    if (!cache || !mac) return 0;

    /* Update existing entry */
    for (uint32_t i = 0; i < AMNI_ARP_MAX_ENTRIES; i++) {
        if (cache->entries[i].valid && cache->entries[i].ip == ip) {
            memcpy(cache->entries[i].mac, mac, 6);
            cache->entries[i].timestamp = ts;
            return 1;
        }
    }

    /* Insert new */
    if (cache->count >= AMNI_ARP_MAX_ENTRIES) return 0;
    for (uint32_t i = 0; i < AMNI_ARP_MAX_ENTRIES; i++) {
        if (!cache->entries[i].valid) {
            cache->entries[i].ip = ip;
            memcpy(cache->entries[i].mac, mac, 6);
            cache->entries[i].timestamp = ts;
            cache->entries[i].valid = 1;
            cache->count++;
            return 1;
        }
    }
    return 0;
}

int amni_arp_lookup(const amni_arp_cache_t* cache, uint32_t ip, uint8_t mac_out[6]) {
    if (!cache || !mac_out) return 0;
    for (uint32_t i = 0; i < AMNI_ARP_MAX_ENTRIES; i++) {
        if (cache->entries[i].valid && cache->entries[i].ip == ip) {
            memcpy(mac_out, cache->entries[i].mac, 6);
            return 1;
        }
    }
    return 0;
}

int amni_arp_remove(amni_arp_cache_t* cache, uint32_t ip) {
    if (!cache) return 0;
    for (uint32_t i = 0; i < AMNI_ARP_MAX_ENTRIES; i++) {
        if (cache->entries[i].valid && cache->entries[i].ip == ip) {
            cache->entries[i].valid = 0;
            cache->count--;
            return 1;
        }
    }
    return 0;
}

void amni_arp_expire(amni_arp_cache_t* cache, uint64_t current_time) {
    if (!cache) return;
    for (uint32_t i = 0; i < AMNI_ARP_MAX_ENTRIES; i++) {
        if (cache->entries[i].valid &&
            current_time - cache->entries[i].timestamp > AMNI_ARP_TIMEOUT) {
            cache->entries[i].valid = 0;
            cache->count--;
        }
    }
}

uint32_t amni_arp_count(const amni_arp_cache_t* cache) {
    return cache ? cache->count : 0;
}
