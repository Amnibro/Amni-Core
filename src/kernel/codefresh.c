#include "amni_core/codefresh.h"
void amni_cfg_init(amni_cfg_t* c, uint32_t concurrency_cap){ c->concurrency_cap=concurrency_cap; c->executed=0u; c->rejected_concurrency_cap=0u; }
uint32_t amni_cfg_step(amni_cfg_t* c, uint32_t concurrent_steps){
  return (concurrent_steps>0u && concurrent_steps<=c->concurrency_cap) ? (++c->executed, 1u) : (++c->rejected_concurrency_cap, 0u);
}
