#include "amni_core/promptfoo.h"
void amni_pfo_init(amni_pfo_t* p){ p->n=0u; p->reported=0u; p->rejected_row_pending=0u; }
uint32_t amni_pfo_add(amni_pfo_t* p, uint32_t row_id){
  if(p->n>=AMNI_PFO_MAX) return 0u;
  p->r[p->n].row_id=row_id; p->r[p->n].completed=0u; ++p->n; return 1u;
}
uint32_t amni_pfo_complete(amni_pfo_t* p, uint32_t row_id){
  for(uint32_t i=0u;i<p->n;++i){
    if(p->r[i].row_id==row_id){ p->r[i].completed=1u; return 1u; }
  }
  return 0u;
}
uint32_t amni_pfo_report(amni_pfo_t* p, uint32_t row_id){
  for(uint32_t i=0u;i<p->n;++i){
    if(p->r[i].row_id==row_id){
      return p->r[i].completed ? (++p->reported, 1u) : (++p->rejected_row_pending, 0u);
    }
  }
  ++p->rejected_row_pending; return 0u;
}
