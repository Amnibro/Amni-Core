#include "amni_core/stitch.h"
void amni_stc_init(amni_stc_t* st){ st->n=0u; st->replicated=0u; st->rejected_rowcount_drift=0u; }
uint32_t amni_stc_configure(amni_stc_t* st, uint32_t stream_id, uint32_t max_delta){
  if(st->n>=AMNI_STC_MAX) return 0u;
  st->s[st->n].stream_id=stream_id; st->s[st->n].max_delta=max_delta;
  st->s[st->n].source_rows=0u; st->s[st->n].target_rows=0u; ++st->n; return 1u;
}
uint32_t amni_stc_replicate(amni_stc_t* st, uint32_t stream_id, uint32_t source_rows, uint32_t target_rows){
  for(uint32_t i=0u;i<st->n;++i){
    if(st->s[i].stream_id==stream_id){
      uint32_t delta=(source_rows>target_rows)?(source_rows-target_rows):(target_rows-source_rows);
      if(delta>st->s[i].max_delta){ ++st->rejected_rowcount_drift; return 0u; }
      st->s[i].source_rows=source_rows; st->s[i].target_rows=target_rows; ++st->replicated; return 1u;
    }
  }
  ++st->rejected_rowcount_drift; return 0u;
}
