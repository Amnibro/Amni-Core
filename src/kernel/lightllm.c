#include "amni_core/lightllm.h"
void amni_ll_init(amni_ll_t* l, uint32_t batch_cap){ l->batch_cap=(batch_cap>AMNI_LL_MAX)?AMNI_LL_MAX:batch_cap; l->inflight=0u; l->admitted=0u; l->rejected_batch_full=0u; }
uint32_t amni_ll_admit(amni_ll_t* l){
  return (l->inflight<l->batch_cap) ? (++l->inflight, ++l->admitted, 1u) : (++l->rejected_batch_full, 0u);
}
uint32_t amni_ll_complete(amni_ll_t* l){
  return (l->inflight>0u) ? (--l->inflight, 1u) : 0u;
}
