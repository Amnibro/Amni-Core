#include "amni_core/yb.h"
void amni_yb_init(amni_yb_t* y){ y->n_tablets=0u; y->served=0u; y->rejected_shard_mismatch=0u; }
uint32_t amni_yb_create_tablet(amni_yb_t* y, uint32_t tablet_id, uint32_t shard_key){
  if(y->n_tablets>=AMNI_YB_MAX_TABLETS) return 0u;
  y->tablets[y->n_tablets].tablet_id=tablet_id; y->tablets[y->n_tablets].shard_key=shard_key; ++y->n_tablets; return 1u;
}
uint32_t amni_yb_route(amni_yb_t* y, uint32_t tablet_id, uint32_t shard_key){
  for(uint32_t i=0u;i<y->n_tablets;++i) if(y->tablets[i].tablet_id==tablet_id){
    if(y->tablets[i].shard_key!=shard_key){ ++y->rejected_shard_mismatch; return 0u; }
    ++y->served; return 1u;
  }
  ++y->rejected_shard_mismatch; return 0u;
}
