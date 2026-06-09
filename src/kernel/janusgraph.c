#include "amni_core/janusgraph.h"
void amni_jg_init(amni_jg_t* j, uint32_t step_limit){
  j->step_limit=(step_limit>AMNI_JG_MAX_STEPS)?AMNI_JG_MAX_STEPS:step_limit;
  j->executed=0u; j->rejected_step_limit_exceeded=0u;
}
uint32_t amni_jg_traverse(amni_jg_t* j, uint32_t steps){
  return (steps<=j->step_limit) ? (j->executed+=steps, 1u) : (++j->rejected_step_limit_exceeded, 0u);
}
