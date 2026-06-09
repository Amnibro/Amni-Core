#include "amni_core/hazelcast.h"
static amni_hz_entry_t* amhz_find(amni_hz_t* h, uint32_t key){ for(uint32_t i=0u;i<h->n_entries;++i) if(h->entries[i].key==key) return &h->entries[i]; return 0; }
void amni_hz_init(amni_hz_t* h){ h->n_entries=0u; h->served_near=0u; h->rejected_stale_near_cache=0u; }
uint32_t amni_hz_put(amni_hz_t* h, uint32_t key, uint32_t server_version){
  amni_hz_entry_t* e=amhz_find(h,key);
  if(e){ e->server_version=server_version; e->near_version=server_version; return 1u; }
  if(h->n_entries>=AMNI_HZ_MAX_ENTRIES) return 0u;
  h->entries[h->n_entries].key=key; h->entries[h->n_entries].server_version=server_version; h->entries[h->n_entries].near_version=server_version; ++h->n_entries; return 1u;
}
uint32_t amni_hz_invalidate_server(amni_hz_t* h, uint32_t key){ amni_hz_entry_t* e=amhz_find(h,key); return e?(++e->server_version,1u):0u; }
uint32_t amni_hz_near_get(amni_hz_t* h, uint32_t key){
  amni_hz_entry_t* e=amhz_find(h,key); if(!e) return 0u;
  if(e->near_version!=e->server_version){ ++h->rejected_stale_near_cache; return 0u; }
  ++h->served_near; return 1u;
}
