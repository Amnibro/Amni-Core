#include "amni_core/octopus.h"
void amni_ocg_init(amni_ocg_t* o, uint32_t channel_cap){ o->channel_cap=channel_cap; o->released=0u; o->rejected_channel_cap=0u; }
uint32_t amni_ocg_release(amni_ocg_t* o, uint32_t channel_count){
  return (channel_count>0u && channel_count<=o->channel_cap) ? (++o->released, 1u) : (++o->rejected_channel_cap, 0u);
}
