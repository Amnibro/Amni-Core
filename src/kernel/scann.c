#include "amni_core/scann.h"
void amni_scn_init(amni_scn_t* s){ s->n=0u; s->quantized=0u; s->rejected_codebook_size=0u; }
uint32_t amni_scn_build(amni_scn_t* s, uint32_t index_id, uint32_t codebook_size){
  if(s->n>=AMNI_SCN_MAX || codebook_size==0u) return 0u;
  s->x[s->n].index_id=index_id; s->x[s->n].codebook_size=codebook_size; ++s->n; return 1u;
}
uint32_t amni_scn_quantize(amni_scn_t* s, uint32_t index_id, uint32_t requested_size){
  for(uint32_t i=0u;i<s->n;++i){
    if(s->x[i].index_id==index_id){
      return (requested_size<=s->x[i].codebook_size) ? (++s->quantized, 1u) : (++s->rejected_codebook_size, 0u);
    }
  }
  ++s->rejected_codebook_size; return 0u;
}
