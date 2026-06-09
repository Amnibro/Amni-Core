#ifndef AMNI_CORE_ARGO_WORKFLOWS_H
#define AMNI_CORE_ARGO_WORKFLOWS_H
#include <stdint.h>
#define AMNI_ARGOWF_MAX_TEMPLATES 16u
typedef struct { uint32_t template_id; uint32_t body_hash; } amni_argowf_tpl_t;
typedef struct { amni_argowf_tpl_t templates[AMNI_ARGOWF_MAX_TEMPLATES]; uint32_t n_templates; uint32_t resolved; uint32_t rejected_template_unresolved; } amni_argowf_t;
void amni_argowf_init(amni_argowf_t*);
uint32_t amni_argowf_register(amni_argowf_t*, uint32_t, uint32_t);
uint32_t amni_argowf_resolve(amni_argowf_t*, uint32_t);
#endif
