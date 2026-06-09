#include "amni_core/mimir.h"
static uint32_t ammimir_has(amni_mimir_t* m, uint32_t mid, uint32_t lh){ for(uint32_t i=0u;i<m->n_series;++i) if(m->series[i].metric_id==mid && m->series[i].labelset_hash==lh) return 1u; return 0u; }
void amni_mimir_init(amni_mimir_t* m, uint32_t cap){ m->n_series=0u; m->cardinality_cap=cap; m->writes=0u; m->rejected_cardinality_exceeded=0u; }
uint32_t amni_mimir_write(amni_mimir_t* m, uint32_t metric_id, uint32_t labelset_hash){
  if(!ammimir_has(m,metric_id,labelset_hash)){
    if(m->n_series>=m->cardinality_cap || m->n_series>=AMNI_MIMIR_MAX_SERIES){ ++m->rejected_cardinality_exceeded; return 0u; }
    amni_mimir_series_t* s=&m->series[m->n_series++]; s->metric_id=metric_id; s->labelset_hash=labelset_hash;
  }
  ++m->writes; return 1u;
}
