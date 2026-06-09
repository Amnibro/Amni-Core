#include "amni_core/milvus.h"
static void ammlv_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_mlv_init(amni_mlv_t* m){ m->n_colls=0u; m->inserts=0u; m->rejected_no_collection=0u; }
uint32_t amni_mlv_create_collection(amni_mlv_t* m, const char* name){
  if(m->n_colls>=AMNI_MLV_MAX_COLLS) return 0u;
  amni_mlv_coll_t* c=&m->colls[m->n_colls++]; ammlv_cp(c->name,name,32u); c->n_vecs=0u; return 1u;
}
uint32_t amni_mlv_drop_collection(amni_mlv_t* m, uint32_t cix){
  if(cix>=m->n_colls) return 0u; m->colls[cix].name[0]='\0'; m->colls[cix].n_vecs=0u; return 1u;
}
uint32_t amni_mlv_insert(amni_mlv_t* m, uint32_t cix){
  if(cix>=m->n_colls){ ++m->rejected_no_collection; return 0u; }
  if(m->colls[cix].name[0]=='\0'){ ++m->rejected_no_collection; return 0u; }
  if(m->colls[cix].n_vecs>=AMNI_MLV_MAX_VECS) return 0u;
  ++m->colls[cix].n_vecs; ++m->inserts; return 1u;
}
