#include "amni_core/beanstalkd.h"
static amni_bns_job_t* ambns_find(amni_bns_t* b, uint32_t jid){ for(uint32_t i=0u;i<b->n_jobs;++i) if(b->jobs[i].job_id==jid) return &b->jobs[i]; return 0; }
void amni_bns_init(amni_bns_t* b){ b->n_jobs=0u; b->reserved_count=0u; b->rejected_job_reserved=0u; }
uint32_t amni_bns_put(amni_bns_t* b, uint32_t jid){
  if(b->n_jobs>=AMNI_BNS_MAX_JOBS) return 0u;
  b->jobs[b->n_jobs].job_id=jid; b->jobs[b->n_jobs].state=AMNI_BNS_STATE_READY; ++b->n_jobs; return 1u;
}
uint32_t amni_bns_reserve(amni_bns_t* b, uint32_t jid){
  amni_bns_job_t* j=ambns_find(b,jid); if(!j) return 0u;
  if(j->state==AMNI_BNS_STATE_RESERVED){ ++b->rejected_job_reserved; return 0u; }
  j->state=AMNI_BNS_STATE_RESERVED; ++b->reserved_count; return 1u;
}
uint32_t amni_bns_release(amni_bns_t* b, uint32_t jid){
  amni_bns_job_t* j=ambns_find(b,jid); return j?(j->state=AMNI_BNS_STATE_READY,1u):0u;
}
