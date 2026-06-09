#include "amni_core/tecton.h"
void amni_tct_init(amni_tct_t* t){ t->n=0u; t->read=0u; t->rejected_point_in_time=0u; }
uint32_t amni_tct_ingest(amni_tct_t* t, uint32_t feat_id, uint32_t event_ts){
  if(t->n>=AMNI_TCT_MAX) return 0u;
  t->f[t->n].feat_id=feat_id; t->f[t->n].event_ts=event_ts; ++t->n; return 1u;
}
uint32_t amni_tct_read(amni_tct_t* t, uint32_t feat_id, uint32_t query_ts){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->f[i].feat_id==feat_id){
      return (t->f[i].event_ts<=query_ts) ? (++t->read, 1u) : (++t->rejected_point_in_time, 0u);
    }
  }
  ++t->rejected_point_in_time; return 0u;
}
