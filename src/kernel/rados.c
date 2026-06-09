#include "amni_core/rados.h"
void amni_rds_init(amni_rds_t* r){ r->n=0u; r->placed=0u; r->rejected_pg_mismatch=0u; }
uint32_t amni_rds_place(amni_rds_t* r, uint32_t obj_id, uint32_t pg_id){
  if(r->n>=AMNI_RDS_MAX) return 0u;
  r->o[r->n].obj_id=obj_id; r->o[r->n].pg_id=pg_id; ++r->n; ++r->placed; return 1u;
}
uint32_t amni_rds_locate(amni_rds_t* r, uint32_t obj_id, uint32_t expected_pg){
  for(uint32_t i=0u;i<r->n;++i){
    if(r->o[i].obj_id==obj_id){
      return (r->o[i].pg_id==expected_pg) ? 1u : (++r->rejected_pg_mismatch, 0u);
    }
  }
  ++r->rejected_pg_mismatch; return 0u;
}
