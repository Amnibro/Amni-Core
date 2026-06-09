#include "amni_core/lmguard.h"
void amni_lmg_init(amni_lmg_t* l, uint32_t n_scanners){ l->n_scanners=n_scanners; l->next_expected=0u; l->advanced=0u; l->rejected_chain_out_of_order=0u; }
uint32_t amni_lmg_step(amni_lmg_t* l, uint32_t scanner_idx){
  return (scanner_idx==l->next_expected && scanner_idx<l->n_scanners) ? (++l->next_expected, ++l->advanced, 1u) : (++l->rejected_chain_out_of_order, 0u);
}
uint32_t amni_lmg_complete(amni_lmg_t* l){ return (l->next_expected==l->n_scanners) ? 1u : 0u; }
