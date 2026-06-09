#include "amni_core/openai_embed.h"
void amni_oai_init(amni_oai_t* o){ o->budget_remaining=AMNI_OAI_BUDGET; o->requests=0u; o->rejected_rate_limit=0u; }
uint32_t amni_oai_embed(amni_oai_t* o){
  if(o->budget_remaining==0u){ ++o->rejected_rate_limit; return 0u; }
  --o->budget_remaining; ++o->requests; return 1u;
}
uint32_t amni_oai_replenish(amni_oai_t* o, uint32_t n){
  uint32_t cap=AMNI_OAI_BUDGET-o->budget_remaining;
  o->budget_remaining+=(n>cap)?cap:n; return 1u;
}
