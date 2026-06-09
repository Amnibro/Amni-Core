#include "amni_core/deepeval.h"
void amni_dve_init(amni_dve_t* d){ d->n=0u; d->passed=0u; d->rejected_ratio_below=0u; }
uint32_t amni_dve_register(amni_dve_t* d, uint32_t suite_id, uint32_t min_ratio_pct){
  if(d->n>=AMNI_DVE_MAX || min_ratio_pct>100u) return 0u;
  d->s[d->n].suite_id=suite_id; d->s[d->n].min_ratio_pct=min_ratio_pct; ++d->n; return 1u;
}
uint32_t amni_dve_run(amni_dve_t* d, uint32_t suite_id, uint32_t pass_count, uint32_t total){
  if(total==0u){ ++d->rejected_ratio_below; return 0u; }
  for(uint32_t i=0u;i<d->n;++i){
    if(d->s[i].suite_id==suite_id){
      return ((pass_count*100u)>=(total*d->s[i].min_ratio_pct)) ? (++d->passed, 1u) : (++d->rejected_ratio_below, 0u);
    }
  }
  ++d->rejected_ratio_below; return 0u;
}
