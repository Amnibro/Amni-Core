#include "amni_core/gte_embed.h"
void amni_gte_init(amni_gte_t* g, uint32_t max_stages){ g->max_stages=max_stages; g->embedded=0u; g->rejected_stage_overflow=0u; }
uint32_t amni_gte_embed(amni_gte_t* g, uint32_t stage_count){
  return (stage_count>0u && stage_count<=g->max_stages) ? (++g->embedded, 1u) : (++g->rejected_stage_overflow, 0u);
}
