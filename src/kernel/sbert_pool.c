#include "amni_core/sbert_pool.h"
void amni_sbp_init(amni_sbp_t* s){ for(uint32_t i=0u;i<AMNI_SBP_N_STRATS;++i) s->pools[i]=0u; s->total=0u; s->rejected_invalid_strategy=0u; }
uint32_t amni_sbp_pool(amni_sbp_t* s, uint32_t strategy){
  if(strategy>=AMNI_SBP_N_STRATS){ ++s->rejected_invalid_strategy; return 0u; }
  ++s->pools[strategy]; ++s->total; return 1u;
}
