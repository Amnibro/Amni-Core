#include "amni_core/trulens.h"
void amni_trl_init(amni_trl_t* t){ t->n=0u; t->evaluated=0u; t->rejected_feedback_unbound=0u; }
uint32_t amni_trl_bind(amni_trl_t* t, uint32_t feedback_id, uint32_t record_id){
  if(t->n>=AMNI_TRL_MAX) return 0u;
  t->b[t->n].feedback_id=feedback_id; t->b[t->n].record_id=record_id; ++t->n; return 1u;
}
uint32_t amni_trl_eval(amni_trl_t* t, uint32_t feedback_id, uint32_t record_id){
  for(uint32_t i=0u;i<t->n;++i){
    if(t->b[i].feedback_id==feedback_id && t->b[i].record_id==record_id){
      ++t->evaluated; return 1u;
    }
  }
  ++t->rejected_feedback_unbound; return 0u;
}
