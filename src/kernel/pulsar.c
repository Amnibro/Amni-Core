#include "amni_core/pulsar.h"
static amni_pls_tenant_t* ampls_find(amni_pls_t* p, uint32_t tid){ for(uint32_t i=0u;i<p->n_tenants;++i) if(p->tenants[i].tenant_id==tid) return &p->tenants[i]; return 0; }
void amni_pls_init(amni_pls_t* p){ p->n_tenants=0u; p->published=0u; p->rejected_quota_exceeded=0u; }
uint32_t amni_pls_provision(amni_pls_t* p, uint32_t tid, uint32_t quota){
  if(p->n_tenants>=AMNI_PLS_MAX_TENANTS) return 0u;
  p->tenants[p->n_tenants].tenant_id=tid; p->tenants[p->n_tenants].quota=quota; p->tenants[p->n_tenants].used=0u; ++p->n_tenants; return 1u;
}
uint32_t amni_pls_publish(amni_pls_t* p, uint32_t tid, uint32_t bytes){
  amni_pls_tenant_t* t=ampls_find(p,tid); if(!t) return 0u;
  if(t->used+bytes>t->quota){ ++p->rejected_quota_exceeded; return 0u; }
  t->used+=bytes; ++p->published; return 1u;
}
