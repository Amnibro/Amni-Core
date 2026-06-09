#include "amni_core/lunary.h"
void amni_lnr_init(amni_lnr_t* l){ l->n=0u; l->logged=0u; l->rejected_event_seq_regress=0u; }
uint32_t amni_lnr_open(amni_lnr_t* l, uint32_t session_id){
  if(l->n>=AMNI_LNR_MAX) return 0u;
  l->s[l->n].session_id=session_id; l->s[l->n].last_seq=0u; ++l->n; return 1u;
}
uint32_t amni_lnr_log(amni_lnr_t* l, uint32_t session_id, uint32_t seq){
  for(uint32_t i=0u;i<l->n;++i){
    if(l->s[i].session_id==session_id){
      return (seq>l->s[i].last_seq) ? (l->s[i].last_seq=seq, ++l->logged, 1u) : (++l->rejected_event_seq_regress, 0u);
    }
  }
  ++l->rejected_event_seq_regress; return 0u;
}
