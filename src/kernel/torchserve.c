#include "amni_core/torchserve.h"
void amni_tss_init(amni_tss_t* t, uint32_t min_alive){ t->n=0u; t->min_alive=min_alive; t->dispatched=0u; t->rejected_pool_unhealthy=0u; }
uint32_t amni_tss_register(amni_tss_t* t, uint32_t worker_id, uint32_t healthy){
  if(t->n>=AMNI_TSS_MAX) return 0u;
  t->w[t->n].worker_id=worker_id; t->w[t->n].healthy=healthy?1u:0u; ++t->n; return 1u;
}
uint32_t amni_tss_dispatch(amni_tss_t* t){
  uint32_t alive=0u;
  for(uint32_t i=0u;i<t->n;++i){ alive += t->w[i].healthy; }
  return (alive>=t->min_alive) ? (++t->dispatched, 1u) : (++t->rejected_pool_unhealthy, 0u);
}
