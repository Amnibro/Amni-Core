#include "amni_core/fivetran.h"
void amni_ftn_init(amni_ftn_t* f){ f->n=0u; f->incrs=0u; f->rejected_cursor_regress=0u; }
uint32_t amni_ftn_register(amni_ftn_t* f, uint32_t conn_id){
  if(f->n>=AMNI_FTN_MAX) return 0u;
  f->c[f->n].conn_id=conn_id; f->c[f->n].cursor=0u; ++f->n; return 1u;
}
uint32_t amni_ftn_advance(amni_ftn_t* f, uint32_t conn_id, uint32_t new_cursor){
  for(uint32_t i=0u;i<f->n;++i){
    if(f->c[i].conn_id==conn_id){
      return (new_cursor>f->c[i].cursor) ? (f->c[i].cursor=new_cursor, ++f->incrs, 1u) : (++f->rejected_cursor_regress, 0u);
    }
  }
  ++f->rejected_cursor_regress; return 0u;
}
