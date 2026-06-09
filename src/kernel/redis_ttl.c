#include "amni_core/redis_ttl.h"
static amni_rdt_entry_t* amrdt_find(amni_rdt_t* r, uint32_t key){ for(uint32_t i=0u;i<r->n_entries;++i) if(r->entries[i].key==key) return &r->entries[i]; return 0; }
void amni_rdt_init(amni_rdt_t* r){ r->n_entries=0u; r->now=0u; r->hits=0u; r->rejected_ttl_expired=0u; }
uint32_t amni_rdt_set(amni_rdt_t* r, uint32_t key, uint32_t ttl){
  amni_rdt_entry_t* e=amrdt_find(r,key);
  if(e){ e->expire_at=r->now+ttl; return 1u; }
  if(r->n_entries>=AMNI_RDT_MAX_KEYS) return 0u;
  r->entries[r->n_entries].key=key; r->entries[r->n_entries].expire_at=r->now+ttl; ++r->n_entries; return 1u;
}
uint32_t amni_rdt_advance(amni_rdt_t* r, uint32_t dt){ r->now+=dt; return 1u; }
uint32_t amni_rdt_get(amni_rdt_t* r, uint32_t key){
  amni_rdt_entry_t* e=amrdt_find(r,key); if(!e) return 0u;
  if(r->now>e->expire_at){ ++r->rejected_ttl_expired; return 0u; }
  ++r->hits; return 1u;
}
