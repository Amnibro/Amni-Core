#include "amni_core/marvin.h"
void amni_mrv_init(amni_mrv_t* m){ m->n=0u; m->coerced=0u; m->rejected_type_mismatch=0u; }
uint32_t amni_mrv_register(amni_mrv_t* m, uint32_t task_id, uint32_t expected_type){
  if(m->n>=AMNI_MRV_MAX) return 0u;
  m->t[m->n].task_id=task_id; m->t[m->n].expected_type=expected_type; ++m->n; return 1u;
}
uint32_t amni_mrv_coerce(amni_mrv_t* m, uint32_t task_id, uint32_t observed_type){
  for(uint32_t i=0u;i<m->n;++i){
    if(m->t[i].task_id==task_id){
      return (m->t[i].expected_type==observed_type) ? (++m->coerced, 1u) : (++m->rejected_type_mismatch, 0u);
    }
  }
  ++m->rejected_type_mismatch; return 0u;
}
