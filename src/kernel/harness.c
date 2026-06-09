#include "amni_core/harness.h"
void amni_hsg_init(amni_hsg_t* h, uint32_t step_cap){ h->step_cap=step_cap; h->deployed=0u; h->rejected_step_cap=0u; }
uint32_t amni_hsg_step(amni_hsg_t* h, uint32_t step_count){
  return (step_count>0u && step_count<=h->step_cap) ? (++h->deployed, 1u) : (++h->rejected_step_cap, 0u);
}
