#ifndef AMNI_CORE_TRITON_SERVE_H
#define AMNI_CORE_TRITON_SERVE_H
#include <stdint.h>
#define AMNI_TRT_MAX_MODELS 16u
#define AMNI_TRT_MAX_BACKENDS 8u
typedef struct { char name[32]; uint32_t backend_id; } amni_trt_model_t;
typedef struct { amni_trt_model_t models[AMNI_TRT_MAX_MODELS]; uint32_t n_models; uint32_t backends[AMNI_TRT_MAX_BACKENDS]; uint32_t n_backends; uint32_t infers; uint32_t rejected_no_backend; } amni_trt_t;
void amni_trt_init(amni_trt_t*);
uint32_t amni_trt_register_backend(amni_trt_t*, uint32_t);
uint32_t amni_trt_register_model(amni_trt_t*, const char*, uint32_t);
uint32_t amni_trt_infer(amni_trt_t*, uint32_t);
#endif
