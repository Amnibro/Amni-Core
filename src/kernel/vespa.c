#include "amni_core/vespa.h"
void amni_vsp_init(amni_vsp_t* v){ v->n=0u; v->scored=0u; v->rejected_rank_mismatch=0u; }
uint32_t amni_vsp_declare(amni_vsp_t* v, uint32_t field_id, uint32_t rank){
  if(v->n>=AMNI_VSP_MAX) return 0u;
  v->f[v->n].field_id=field_id; v->f[v->n].rank=rank; ++v->n; return 1u;
}
uint32_t amni_vsp_feed(amni_vsp_t* v, uint32_t field_id, uint32_t rank){
  for(uint32_t i=0u;i<v->n;++i){
    if(v->f[i].field_id==field_id){
      return (v->f[i].rank==rank) ? (++v->scored, 1u) : (++v->rejected_rank_mismatch, 0u);
    }
  }
  ++v->rejected_rank_mismatch; return 0u;
}
