#ifndef AMNI_CORE_CTRANSLATE2_H
#define AMNI_CORE_CTRANSLATE2_H
#include <stdint.h>
#define AMNI_CT2_MAX 16u
#define AMNI_CT2_DEV_CPU 1u
#define AMNI_CT2_DEV_CUDA 2u
typedef struct { uint32_t model_id; uint32_t device; } amni_ct2_model_t;
typedef struct { amni_ct2_model_t m[AMNI_CT2_MAX]; uint32_t n; uint32_t translated; uint32_t rejected_device_unavailable; } amni_ct2_t;
void amni_ct2_init(amni_ct2_t* c);
uint32_t amni_ct2_load(amni_ct2_t* c, uint32_t model_id, uint32_t device);
uint32_t amni_ct2_translate(amni_ct2_t* c, uint32_t model_id, uint32_t request_device);
#endif
