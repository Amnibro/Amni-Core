#include "amni_core/arangodb.h"
void amni_adb_init(amni_adb_t* a){ a->n=0u; a->written=0u; a->rejected_kind_mismatch=0u; }
uint32_t amni_adb_create(amni_adb_t* a, uint32_t col_id, uint32_t kind){
  if(a->n>=AMNI_ADB_MAX || (kind!=AMNI_ADB_KIND_DOC && kind!=AMNI_ADB_KIND_EDGE)) return 0u;
  a->c[a->n].col_id=col_id; a->c[a->n].kind=kind; ++a->n; return 1u;
}
uint32_t amni_adb_write(amni_adb_t* a, uint32_t col_id, uint32_t kind){
  for(uint32_t i=0u;i<a->n;++i){
    if(a->c[i].col_id==col_id){
      return (a->c[i].kind==kind) ? (++a->written, 1u) : (++a->rejected_kind_mismatch, 0u);
    }
  }
  ++a->rejected_kind_mismatch; return 0u;
}
