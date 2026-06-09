#include "amni_core/airbyte.h"
void amni_abt_init(amni_abt_t* a){ a->n=0u; a->synced=0u; a->rejected_token_expired=0u; }
uint32_t amni_abt_register(amni_abt_t* a, uint32_t conn_id, uint32_t token_exp){
  if(a->n>=AMNI_ABT_MAX) return 0u;
  a->c[a->n].conn_id=conn_id; a->c[a->n].token_exp=token_exp; ++a->n; return 1u;
}
uint32_t amni_abt_sync(amni_abt_t* a, uint32_t conn_id, uint32_t now){
  for(uint32_t i=0u;i<a->n;++i){
    if(a->c[i].conn_id==conn_id){
      return (now<=a->c[i].token_exp) ? (++a->synced, 1u) : (++a->rejected_token_expired, 0u);
    }
  }
  ++a->rejected_token_expired; return 0u;
}
