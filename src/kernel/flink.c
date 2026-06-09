#include "amni_core/flink.h"
static void amfk_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_flink_init(amni_flink_t* f){ f->n_jobs=0u; f->ckpts_taken=0u; f->rejected_not_running=0u; }
uint32_t amni_flink_create(amni_flink_t* f, const char* name){
  if(f->n_jobs>=AMNI_FLINK_MAX_JOBS) return 0u;
  amni_flink_job_t* j=&f->jobs[f->n_jobs++]; amfk_cp(j->name,name,64u); j->status=AMNI_FLINK_CREATED; j->n_ckpts=0u; return 1u;
}
uint32_t amni_flink_start(amni_flink_t* f, uint32_t jix){
  if(jix>=f->n_jobs) return 0u; amni_flink_job_t* j=&f->jobs[jix];
  if(j->status!=AMNI_FLINK_CREATED) return 0u; j->status=AMNI_FLINK_RUNNING; return 1u;
}
uint32_t amni_flink_suspend(amni_flink_t* f, uint32_t jix){
  if(jix>=f->n_jobs) return 0u; amni_flink_job_t* j=&f->jobs[jix];
  if(j->status!=AMNI_FLINK_RUNNING) return 0u; j->status=AMNI_FLINK_SUSPENDED; return 1u;
}
uint32_t amni_flink_resume(amni_flink_t* f, uint32_t jix){
  if(jix>=f->n_jobs) return 0u; amni_flink_job_t* j=&f->jobs[jix];
  if(j->status!=AMNI_FLINK_SUSPENDED) return 0u; j->status=AMNI_FLINK_RUNNING; return 1u;
}
uint32_t amni_flink_finish(amni_flink_t* f, uint32_t jix){
  if(jix>=f->n_jobs) return 0u; amni_flink_job_t* j=&f->jobs[jix];
  if(j->status!=AMNI_FLINK_RUNNING) return 0u; j->status=AMNI_FLINK_FINISHED; return 1u;
}
uint32_t amni_flink_checkpoint(amni_flink_t* f, uint32_t jix){
  if(jix>=f->n_jobs) return 0u; amni_flink_job_t* j=&f->jobs[jix];
  if(j->status!=AMNI_FLINK_RUNNING){ ++f->rejected_not_running; return 0u; }
  if(j->n_ckpts>=AMNI_FLINK_MAX_CKPTS) return 0u;
  j->ckpts[j->n_ckpts].id=j->n_ckpts; ++j->n_ckpts; ++f->ckpts_taken; return 1u;
}
