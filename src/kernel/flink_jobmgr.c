#include "amni_core/flink_jobmgr.h"
void amni_fjm_init(amni_fjm_t* f, uint32_t cap){ f->n_slots=0u; f->cap=(cap>AMNI_FJM_MAX_SLOTS)?AMNI_FJM_MAX_SLOTS:cap; f->assigned=0u; f->rejected_slot_exhausted=0u; }
uint32_t amni_fjm_assign(amni_fjm_t* f, uint32_t job_id, uint32_t task_id){
  if(f->n_slots>=f->cap){ ++f->rejected_slot_exhausted; return 0u; }
  f->slots[f->n_slots].job_id=job_id; f->slots[f->n_slots].task_id=task_id; ++f->n_slots; ++f->assigned; return 1u;
}
uint32_t amni_fjm_release(amni_fjm_t* f, uint32_t task_id){
  for(uint32_t i=0u;i<f->n_slots;++i) if(f->slots[i].task_id==task_id){
    f->slots[i]=f->slots[--f->n_slots]; return 1u;
  }
  return 0u;
}
