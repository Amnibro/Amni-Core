#ifndef AMNI_CORE_ARP_H
#define AMNI_CORE_ARP_H
#include <stdint.h>

#define AMNI_ARP_MAX_ENTRIES 32u
#define AMNI_ARP_TIMEOUT     300u  /* 5 minutes in seconds */

typedef struct {
    uint32_t ip;
    uint8_t  mac[6];
    uint64_t timestamp;
    uint8_t  valid;
} amni_arp_entry_t;

typedef struct {
    amni_arp_entry_t entries[AMNI_ARP_MAX_ENTRIES];
    uint32_t count;
} amni_arp_cache_t;

void amni_arp_init(amni_arp_cache_t* cache);
int amni_arp_insert(amni_arp_cache_t* cache, uint32_t ip, const uint8_t mac[6], uint64_t ts);
int amni_arp_lookup(const amni_arp_cache_t* cache, uint32_t ip, uint8_t mac_out[6]);
int amni_arp_remove(amni_arp_cache_t* cache, uint32_t ip);
void amni_arp_expire(amni_arp_cache_t* cache, uint64_t current_time);
uint32_t amni_arp_count(const amni_arp_cache_t* cache);

#endif
