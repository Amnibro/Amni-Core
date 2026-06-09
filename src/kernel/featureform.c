#include "amni_core/featureform.h"
void amni_ff_init(amni_ff_t* f, uint32_t max_depth){ f->cnt=0u; f->max_depth=max_depth; f->registered=0u; f->rejected_lineage_depth=0u; }
uint32_t amni_ff_register(amni_ff_t* f, uint32_t feat_id, uint32_t parent_id){
  if(f->cnt>=AMNI_FF_MAX) return 0u;
  uint32_t d=0u;
  if(parent_id!=0u){
    uint32_t found=0u;
    for(uint32_t i=0u;i<f->cnt;++i){ if(f->n[i].feat_id==parent_id){ d=f->n[i].depth+1u; found=1u; break; } }
    if(!found){ ++f->rejected_lineage_depth; return 0u; }
  }
  if(d>f->max_depth){ ++f->rejected_lineage_depth; return 0u; }
  f->n[f->cnt].feat_id=feat_id; f->n[f->cnt].parent_id=parent_id; f->n[f->cnt].depth=d; ++f->cnt; ++f->registered; return 1u;
}
