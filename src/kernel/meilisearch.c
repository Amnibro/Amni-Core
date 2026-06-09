#include "amni_core/meilisearch.h"
void amni_ms_init(amni_ms_t* m, uint32_t budget){ m->typo_budget=budget; m->queries=0u; m->rejected_typo_budget_exceeded=0u; }
uint32_t amni_ms_query(amni_ms_t* m, uint32_t typo_count){
  if(typo_count>m->typo_budget){ ++m->rejected_typo_budget_exceeded; return 0u; }
  ++m->queries; return 1u;
}
