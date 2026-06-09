#include "amni_core/chroma.h"
static void amchr_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_chr_init(amni_chr_t* c){ c->n_colls=0u; c->adds=0u; c->rejected_dup_id=0u; }
uint32_t amni_chr_create(amni_chr_t* c, const char* name){
  if(c->n_colls>=AMNI_CHR_MAX_COLLS) return 0u;
  amni_chr_coll_t* co=&c->colls[c->n_colls++]; amchr_cp(co->name,name,32u); co->n_ids=0u; return 1u;
}
uint32_t amni_chr_add(amni_chr_t* c, uint32_t cix, uint32_t id){
  if(cix>=c->n_colls) return 0u; amni_chr_coll_t* co=&c->colls[cix];
  for(uint32_t i=0u;i<co->n_ids;++i) if(co->ids[i]==id){ ++c->rejected_dup_id; return 0u; }
  if(co->n_ids>=AMNI_CHR_MAX_IDS) return 0u;
  co->ids[co->n_ids++]=id; ++c->adds; return 1u;
}
