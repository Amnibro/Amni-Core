#include "amni_core/deepspeed.h"
void amni_ds_init(amni_ds_t* d){ d->n=0u; d->stepped=0u; d->rejected_stage_regress=0u; }
uint32_t amni_ds_start(amni_ds_t* d, uint32_t job_id, uint32_t zero_stage){
  if(d->n>=AMNI_DS_MAX || zero_stage>3u) return 0u;
  d->j[d->n].job_id=job_id; d->j[d->n].zero_stage=zero_stage; ++d->n; return 1u;
}
uint32_t amni_ds_transition(amni_ds_t* d, uint32_t job_id, uint32_t new_stage){
  if(new_stage>3u){ ++d->rejected_stage_regress; return 0u; }
  for(uint32_t i=0u;i<d->n;++i){
    if(d->j[i].job_id==job_id){
      return (new_stage>=d->j[i].zero_stage) ? (d->j[i].zero_stage=new_stage, ++d->stepped, 1u) : (++d->rejected_stage_regress, 0u);
    }
  }
  ++d->rejected_stage_regress; return 0u;
}
