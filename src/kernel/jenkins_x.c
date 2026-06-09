#include "amni_core/jenkins_x.h"
void amni_jxg_init(amni_jxg_t* j, uint32_t env_cap){ j->env_cap=env_cap; j->promoted=0u; j->rejected_promo_env_cap=0u; }
uint32_t amni_jxg_promote(amni_jxg_t* j, uint32_t env_count){
  return (env_count>0u && env_count<=j->env_cap) ? (++j->promoted, 1u) : (++j->rejected_promo_env_cap, 0u);
}
