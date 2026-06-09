#include "amni_core/inspect_ai.h"
void amni_iai_init(amni_iai_t* i){ i->n=0u; i->accepted=0u; i->rejected_sample_id_dup=0u; }
uint32_t amni_iai_add(amni_iai_t* i, uint32_t sample_id){
  if(i->n>=AMNI_IAI_MAX) return 0u;
  for(uint32_t k=0u;k<i->n;++k){
    if(i->ids[k]==sample_id){ ++i->rejected_sample_id_dup; return 0u; }
  }
  i->ids[i->n]=sample_id; ++i->n; ++i->accepted; return 1u;
}
