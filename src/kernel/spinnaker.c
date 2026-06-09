#include "amni_core/spinnaker.h"
void amni_spg_init(amni_spg_t* s, uint32_t stage_cap){ s->stage_cap=stage_cap; s->executed=0u; s->rejected_stage_cap=0u; }
uint32_t amni_spg_stage(amni_spg_t* s, uint32_t stage_count){
  return (stage_count>0u && stage_count<=s->stage_cap) ? (++s->executed, 1u) : (++s->rejected_stage_cap, 0u);
}
