#include "amni_core/pinecone.h"
void amni_pcn_init(amni_pcn_t* p){ p->cnt=0u; p->upserted=0u; p->rejected_quota_exhausted=0u; }
uint32_t amni_pcn_create(amni_pcn_t* p, uint32_t ns_id, uint32_t quota){
  if(p->cnt>=AMNI_PCN_MAX) return 0u;
  p->n[p->cnt].ns_id=ns_id; p->n[p->cnt].quota=quota; p->n[p->cnt].used=0u; ++p->cnt; return 1u;
}
uint32_t amni_pcn_upsert(amni_pcn_t* p, uint32_t ns_id){
  for(uint32_t i=0u;i<p->cnt;++i){
    if(p->n[i].ns_id==ns_id){
      if(p->n[i].used>=p->n[i].quota){ ++p->rejected_quota_exhausted; return 0u; }
      ++p->n[i].used; ++p->upserted; return 1u;
    }
  }
  ++p->rejected_quota_exhausted; return 0u;
}
