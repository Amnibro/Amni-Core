#include "amni_core/langfuse.h"
void amni_lfs_init(amni_lfs_t* l){ l->n=0u; l->recorded=0u; l->rejected_parent_unknown=0u; }
static uint32_t amni_lfs_has(amni_lfs_t* l, uint32_t id){
  for(uint32_t i=0u;i<l->n;++i){ if(l->s[i].span_id==id) return 1u; }
  return 0u;
}
uint32_t amni_lfs_record(amni_lfs_t* l, uint32_t span_id, uint32_t parent_id){
  if(l->n>=AMNI_LFS_MAX) return 0u;
  if(parent_id!=0u && !amni_lfs_has(l, parent_id)){ ++l->rejected_parent_unknown; return 0u; }
  l->s[l->n].span_id=span_id; l->s[l->n].parent_id=parent_id; ++l->n; ++l->recorded; return 1u;
}
