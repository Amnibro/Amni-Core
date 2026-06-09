#include "amni_core/guidance.h"
void amni_gd_init(amni_gd_t* g){ g->n=0u; g->generated=0u; g->rejected_grammar_hash=0u; }
uint32_t amni_gd_register(amni_gd_t* g, uint32_t grammar_id, uint32_t grammar_hash){
  if(g->n>=AMNI_GD_MAX) return 0u;
  g->g[g->n].grammar_id=grammar_id; g->g[g->n].grammar_hash=grammar_hash; ++g->n; return 1u;
}
uint32_t amni_gd_generate(amni_gd_t* g, uint32_t grammar_id, uint32_t observed_hash){
  for(uint32_t i=0u;i<g->n;++i){
    if(g->g[i].grammar_id==grammar_id){
      return (g->g[i].grammar_hash==observed_hash) ? (++g->generated, 1u) : (++g->rejected_grammar_hash, 0u);
    }
  }
  ++g->rejected_grammar_hash; return 0u;
}
