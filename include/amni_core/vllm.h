#ifndef AMNI_CORE_VLLM_H
#define AMNI_CORE_VLLM_H
#include <stdint.h>
#define AMNI_VLLM_MAX_BLOCKS 64u
#define AMNI_VLLM_MAX_REQS 16u
typedef struct { uint32_t req_id; uint32_t blocks_held; } amni_vllm_req_t;
typedef struct { amni_vllm_req_t reqs[AMNI_VLLM_MAX_REQS]; uint32_t n_reqs; uint32_t blocks_used; uint32_t generated; uint32_t rejected_kv_full; } amni_vllm_t;
void amni_vllm_init(amni_vllm_t*);
uint32_t amni_vllm_admit(amni_vllm_t*, uint32_t, uint32_t);
uint32_t amni_vllm_step(amni_vllm_t*, uint32_t);
uint32_t amni_vllm_release(amni_vllm_t*, uint32_t);
#endif
