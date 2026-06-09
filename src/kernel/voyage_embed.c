#include "amni_core/voyage_embed.h"
void amni_voy_init(amni_voy_t* v, uint32_t expected_dim){ v->expected_dim=expected_dim; v->embedded=0u; v->rejected_dim_mismatch=0u; }
uint32_t amni_voy_embed(amni_voy_t* v, uint32_t observed_dim){
  return (observed_dim==v->expected_dim) ? (++v->embedded, 1u) : (++v->rejected_dim_mismatch, 0u);
}
