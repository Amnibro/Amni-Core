#include "amni_core/bge_embed.h"
void amni_bgee_init(amni_bgee_t* b){ b->normalized=0u; b->rejected_not_normalized=0u; }
uint32_t amni_bgee_embed(amni_bgee_t* b, uint32_t norm_sq_x1e6){
  uint32_t lo=AMNI_BGEE_TARGET-AMNI_BGEE_TOL;
  uint32_t hi=AMNI_BGEE_TARGET+AMNI_BGEE_TOL;
  return (norm_sq_x1e6>=lo && norm_sq_x1e6<=hi) ? (++b->normalized, 1u) : (++b->rejected_not_normalized, 0u);
}
