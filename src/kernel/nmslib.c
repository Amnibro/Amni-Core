#include "amni_core/nmslib.h"
void amni_nms_init(amni_nms_t* n){ n->n=0u; n->searched=0u; n->rejected_depth_exceeded=0u; }
uint32_t amni_nms_build(amni_nms_t* n, uint32_t index_id, uint32_t max_depth){
  if(n->n>=AMNI_NMS_MAX) return 0u;
  n->x[n->n].index_id=index_id; n->x[n->n].max_depth=max_depth; ++n->n; return 1u;
}
uint32_t amni_nms_search(amni_nms_t* n, uint32_t index_id, uint32_t walk_depth){
  for(uint32_t i=0u;i<n->n;++i){
    if(n->x[i].index_id==index_id){
      return (walk_depth<=n->x[i].max_depth) ? (++n->searched, 1u) : (++n->rejected_depth_exceeded, 0u);
    }
  }
  ++n->rejected_depth_exceeded; return 0u;
}
