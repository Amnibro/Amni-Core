#include "amni_core/tantivy.h"
void amni_tv_init(amni_tv_t* t){ t->n_segs=0u; t->last_seg_id=0u; t->merged=0u; t->rejected_segment_out_of_order=0u; }
uint32_t amni_tv_commit_segment(amni_tv_t* t, uint32_t segment_id){
  if(t->n_segs>=AMNI_TV_MAX_SEGMENTS) return 0u;
  if(segment_id<=t->last_seg_id){ ++t->rejected_segment_out_of_order; return 0u; }
  t->segs[t->n_segs++].segment_id=segment_id; t->last_seg_id=segment_id; ++t->merged; return 1u;
}
