#include "amni_core/bge_rerank.h"
void amni_bge_init(amni_bge_t* b, uint32_t threshold){ b->n_pairs=0u; b->threshold=threshold; b->accepted=0u; b->rejected_below_threshold=0u; }
uint32_t amni_bge_score(amni_bge_t* b, uint32_t doc_id, uint32_t score){
  if(score<b->threshold){ ++b->rejected_below_threshold; return 0u; }
  if(b->n_pairs>=AMNI_BGE_MAX_PAIRS) return 0u;
  amni_bge_pair_t* p=&b->pairs[b->n_pairs++]; p->doc_id=doc_id; p->score=score; ++b->accepted; return 1u;
}
