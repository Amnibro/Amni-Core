#ifndef AMNI_CORE_EXLLAMA_H
#define AMNI_CORE_EXLLAMA_H
#include <stdint.h>
#define AMNI_XL_MAX 16u
typedef struct { uint32_t model_id; uint32_t quant_dtype; } amni_xl_model_t;
typedef struct { amni_xl_model_t m[AMNI_XL_MAX]; uint32_t n; uint32_t infered; uint32_t rejected_quant_dtype; } amni_xl_t;
void amni_xl_init(amni_xl_t* x);
uint32_t amni_xl_load(amni_xl_t* x, uint32_t model_id, uint32_t quant_dtype);
uint32_t amni_xl_infer(amni_xl_t* x, uint32_t model_id, uint32_t kernel_dtype);
#endif
