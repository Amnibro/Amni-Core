#include "amni_core/minio.h"
void amni_mio_init(amni_mio_t* m){ m->n=0u; m->checked=0u; m->rejected_policy_deny=0u; }
uint32_t amni_mio_bind(amni_mio_t* m, uint32_t bucket_id, uint32_t policy_mask){
  if(m->n>=AMNI_MIO_MAX) return 0u;
  m->b[m->n].bucket_id=bucket_id; m->b[m->n].policy_mask=policy_mask; ++m->n; return 1u;
}
uint32_t amni_mio_check(amni_mio_t* m, uint32_t bucket_id, uint32_t required){
  ++m->checked;
  for(uint32_t i=0u;i<m->n;++i){
    if(m->b[i].bucket_id==bucket_id){
      return ((m->b[i].policy_mask & required)==required) ? 1u : (++m->rejected_policy_deny, 0u);
    }
  }
  ++m->rejected_policy_deny; return 0u;
}
