#include "amni_core/rebuff.h"
void amni_rbf_init(amni_rbf_t* r, uint32_t canary){ r->canary=canary; r->verified=0u; r->rejected_canary_mismatch=0u; }
uint32_t amni_rbf_check(amni_rbf_t* r, uint32_t observed_canary){
  return (observed_canary==r->canary) ? (++r->verified, 1u) : (++r->rejected_canary_mismatch, 0u);
}
