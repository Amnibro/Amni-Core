#ifndef AMNI_CORE_TENSORRT_LLM_H
#define AMNI_CORE_TENSORRT_LLM_H
#include <stdint.h>
#define AMNI_TRTL_MAX 16u
typedef struct { uint32_t engine_id; uint32_t build_hash; } amni_trtl_eng_t;
typedef struct { amni_trtl_eng_t e[AMNI_TRTL_MAX]; uint32_t n; uint32_t run; uint32_t rejected_engine_hash; } amni_trtl_t;
void amni_trtl_init(amni_trtl_t* t);
uint32_t amni_trtl_build(amni_trtl_t* t, uint32_t engine_id, uint32_t build_hash);
uint32_t amni_trtl_run(amni_trtl_t* t, uint32_t engine_id, uint32_t binary_hash);
#endif
