#include "amni_core/kdb.h"
void amni_kxt_init(amni_kxt_t* k){ k->n=0u; k->appended=0u; k->rejected_ts_nonmonotonic=0u; }
uint32_t amni_kxt_open(amni_kxt_t* k, uint32_t tbl_id){
  if(k->n>=AMNI_KXT_MAX) return 0u;
  k->t[k->n].tbl_id=tbl_id; k->t[k->n].last_ts=0u; k->t[k->n].rows=0u; ++k->n; return 1u;
}
uint32_t amni_kxt_append(amni_kxt_t* k, uint32_t tbl_id, uint32_t ts){
  for(uint32_t i=0u;i<k->n;++i){
    if(k->t[i].tbl_id==tbl_id){
      if(ts<=k->t[i].last_ts && k->t[i].rows!=0u){ ++k->rejected_ts_nonmonotonic; return 0u; }
      k->t[i].last_ts=ts; ++k->t[i].rows; ++k->appended; return 1u;
    }
  }
  ++k->rejected_ts_nonmonotonic; return 0u;
}
