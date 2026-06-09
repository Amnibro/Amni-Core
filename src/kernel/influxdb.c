#include "amni_core/influxdb.h"
void amni_idb_init(amni_idb_t* i){ i->n=0u; i->written=0u; i->rejected_retention_expired=0u; }
uint32_t amni_idb_bind(amni_idb_t* i, uint32_t bucket_id, uint32_t retention){
  if(i->n>=AMNI_IDB_MAX) return 0u;
  i->b[i->n].bucket_id=bucket_id; i->b[i->n].retention=retention; ++i->n; return 1u;
}
uint32_t amni_idb_write(amni_idb_t* i, uint32_t bucket_id, uint32_t now, uint32_t ts){
  for(uint32_t k=0u;k<i->n;++k){
    if(i->b[k].bucket_id==bucket_id){
      return ((now>=ts) && (now-ts<=i->b[k].retention)) ? (++i->written, 1u) : (++i->rejected_retention_expired, 0u);
    }
  }
  ++i->rejected_retention_expired; return 0u;
}
