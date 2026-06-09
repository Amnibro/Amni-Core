#ifndef AMNI_CORE_LIGHTLLM_H
#define AMNI_CORE_LIGHTLLM_H
#include <stdint.h>
#define AMNI_LL_MAX 32u
typedef struct { uint32_t batch_cap; uint32_t inflight; uint32_t admitted; uint32_t rejected_batch_full; } amni_ll_t;
void amni_ll_init(amni_ll_t* l, uint32_t batch_cap);
uint32_t amni_ll_admit(amni_ll_t* l);
uint32_t amni_ll_complete(amni_ll_t* l);
#endif
