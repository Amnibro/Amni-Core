#include "amni_core/qdrant.h"
static void amqdr_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_qdr_init(amni_qdr_t* q){ q->n_colls=0u; q->inserts=0u; q->rejected_dim_mismatch=0u; }
uint32_t amni_qdr_create(amni_qdr_t* q, const char* name, uint32_t dim){
  if(q->n_colls>=AMNI_QDR_MAX_COLLS) return 0u;
  amni_qdr_coll_t* c=&q->colls[q->n_colls++]; amqdr_cp(c->name,name,32u); c->embed_dim=dim; c->n_pts=0u; return 1u;
}
uint32_t amni_qdr_insert(amni_qdr_t* q, uint32_t cix, uint32_t id, const float* vec, uint32_t dim){
  if(cix>=q->n_colls) return 0u; amni_qdr_coll_t* c=&q->colls[cix];
  if(dim!=c->embed_dim){ ++q->rejected_dim_mismatch; return 0u; }
  if(c->n_pts>=AMNI_QDR_MAX_VECS) return 0u;
  amni_qdr_pt_t* p=&c->pts[c->n_pts++]; p->id=id;
  for(uint32_t i=0u;i<AMNI_QDR_DIM;++i) p->vec[i]=(i<dim)?vec[i]:0.0f;
  ++q->inserts; return 1u;
}
