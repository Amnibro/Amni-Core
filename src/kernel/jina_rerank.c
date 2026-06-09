#include "amni_core/jina_rerank.h"
void amni_jnr_init(amni_jnr_t* j, uint32_t min_score_x1e6){ j->min_score_x1e6=min_score_x1e6; j->accepted=0u; j->rejected_score_below=0u; }
uint32_t amni_jnr_score(amni_jnr_t* j, uint32_t observed_score_x1e6){
  return (observed_score_x1e6>=j->min_score_x1e6) ? (++j->accepted, 1u) : (++j->rejected_score_below, 0u);
}
