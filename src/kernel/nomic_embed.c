#include "amni_core/nomic_embed.h"
void amni_nmc_init(amni_nmc_t* n, uint32_t batch_cap){ n->batch_cap=batch_cap; n->embedded=0u; n->rejected_batch_cap=0u; }
uint32_t amni_nmc_embed(amni_nmc_t* n, uint32_t batch_size){
  return (batch_size>0u && batch_size<=n->batch_cap) ? (++n->embedded, 1u) : (++n->rejected_batch_cap, 0u);
}
