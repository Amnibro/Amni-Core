#include "amni_core/kserve.h"
void amni_ksv_init(amni_ksv_t* k){ k->n=0u; k->promoted=0u; k->rejected_rev_regress=0u; }
uint32_t amni_ksv_deploy(amni_ksv_t* k, uint32_t svc_id, uint32_t initial_rev){
  if(k->n>=AMNI_KSV_MAX) return 0u;
  k->s[k->n].svc_id=svc_id; k->s[k->n].live_rev=initial_rev; ++k->n; return 1u;
}
uint32_t amni_ksv_promote(amni_ksv_t* k, uint32_t svc_id, uint32_t new_rev){
  for(uint32_t i=0u;i<k->n;++i){
    if(k->s[i].svc_id==svc_id){
      return (new_rev>k->s[i].live_rev) ? (k->s[i].live_rev=new_rev, ++k->promoted, 1u) : (++k->rejected_rev_regress, 0u);
    }
  }
  ++k->rejected_rev_regress; return 0u;
}
