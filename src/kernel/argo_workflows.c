#include "amni_core/argo_workflows.h"
void amni_argowf_init(amni_argowf_t* a){ a->n_templates=0u; a->resolved=0u; a->rejected_template_unresolved=0u; }
uint32_t amni_argowf_register(amni_argowf_t* a, uint32_t tid, uint32_t body){
  if(a->n_templates>=AMNI_ARGOWF_MAX_TEMPLATES) return 0u;
  a->templates[a->n_templates].template_id=tid; a->templates[a->n_templates].body_hash=body; ++a->n_templates; return 1u;
}
uint32_t amni_argowf_resolve(amni_argowf_t* a, uint32_t tid){
  for(uint32_t i=0u;i<a->n_templates;++i) if(a->templates[i].template_id==tid){ ++a->resolved; return a->templates[i].body_hash; }
  ++a->rejected_template_unresolved; return 0u;
}
