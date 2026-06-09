#include "amni_core/marqo.h"
void amni_mq_init(amni_mq_t* m){ m->n=0u; m->queried=0u; m->rejected_model_hash=0u; }
uint32_t amni_mq_pin(amni_mq_t* m, uint32_t index_id, uint32_t model_hash){
  if(m->n>=AMNI_MQ_MAX) return 0u;
  m->x[m->n].index_id=index_id; m->x[m->n].model_hash=model_hash; ++m->n; return 1u;
}
uint32_t amni_mq_search(amni_mq_t* m, uint32_t index_id, uint32_t query_model_hash){
  for(uint32_t i=0u;i<m->n;++i){
    if(m->x[i].index_id==index_id){
      return (m->x[i].model_hash==query_model_hash) ? (++m->queried, 1u) : (++m->rejected_model_hash, 0u);
    }
  }
  ++m->rejected_model_hash; return 0u;
}
