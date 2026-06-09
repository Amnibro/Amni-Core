#include "amni_core/vllm.h"
static amni_vllm_req_t* amvllm_find(amni_vllm_t* v, uint32_t rid){ for(uint32_t i=0u;i<v->n_reqs;++i) if(v->reqs[i].req_id==rid) return &v->reqs[i]; return 0; }
void amni_vllm_init(amni_vllm_t* v){ v->n_reqs=0u; v->blocks_used=0u; v->generated=0u; v->rejected_kv_full=0u; }
uint32_t amni_vllm_admit(amni_vllm_t* v, uint32_t rid, uint32_t blocks){
  if(v->blocks_used+blocks>AMNI_VLLM_MAX_BLOCKS){ ++v->rejected_kv_full; return 0u; }
  if(v->n_reqs>=AMNI_VLLM_MAX_REQS) return 0u;
  amni_vllm_req_t* r=&v->reqs[v->n_reqs++]; r->req_id=rid; r->blocks_held=blocks; v->blocks_used+=blocks; return 1u;
}
uint32_t amni_vllm_step(amni_vllm_t* v, uint32_t rid){
  amni_vllm_req_t* r=amvllm_find(v,rid); if(!r) return 0u; ++v->generated; return 1u;
}
uint32_t amni_vllm_release(amni_vllm_t* v, uint32_t rid){
  amni_vllm_req_t* r=amvllm_find(v,rid); if(!r) return 0u;
  v->blocks_used-=r->blocks_held; r->blocks_held=0u; return 1u;
}
