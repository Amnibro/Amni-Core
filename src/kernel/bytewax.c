#include "amni_core/bytewax.h"
void amni_bw_init(amni_bw_t* b){ b->n=0u; b->resumed=0u; b->rejected_checkpoint_regress=0u; }
uint32_t amni_bw_register(amni_bw_t* b, uint32_t op_id){
  if(b->n>=AMNI_BW_MAX) return 0u;
  b->o[b->n].op_id=op_id; b->o[b->n].last_ckpt=0u; ++b->n; return 1u;
}
uint32_t amni_bw_checkpoint(amni_bw_t* b, uint32_t op_id, uint32_t ckpt){
  for(uint32_t i=0u;i<b->n;++i){
    if(b->o[i].op_id==op_id){
      return (ckpt>b->o[i].last_ckpt) ? (b->o[i].last_ckpt=ckpt, ++b->resumed, 1u) : (++b->rejected_checkpoint_regress, 0u);
    }
  }
  ++b->rejected_checkpoint_regress; return 0u;
}
