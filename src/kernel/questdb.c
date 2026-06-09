#include "amni_core/questdb.h"
void amni_qdb_init(amni_qdb_t* q){ q->n=0u; q->inserted=0u; q->rejected_partition_bound=0u; }
uint32_t amni_qdb_add(amni_qdb_t* q, uint32_t part_id, uint32_t t_min, uint32_t t_max){
  if(q->n>=AMNI_QDB_MAX || t_max<t_min) return 0u;
  q->p[q->n].part_id=part_id; q->p[q->n].t_min=t_min; q->p[q->n].t_max=t_max; ++q->n; return 1u;
}
uint32_t amni_qdb_insert(amni_qdb_t* q, uint32_t part_id, uint32_t ts){
  for(uint32_t k=0u;k<q->n;++k){
    if(q->p[k].part_id==part_id){
      return (ts>=q->p[k].t_min && ts<=q->p[k].t_max) ? (++q->inserted, 1u) : (++q->rejected_partition_bound, 0u);
    }
  }
  ++q->rejected_partition_bound; return 0u;
}
