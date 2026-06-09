#ifndef AMNI_CORE_NVIDIA_NIM_H
#define AMNI_CORE_NVIDIA_NIM_H
#include <stdint.h>
#define AMNI_NIM_MAX 16u
typedef struct { uint32_t model_id; uint32_t allowlisted; } amni_nim_model_t;
typedef struct { amni_nim_model_t m[AMNI_NIM_MAX]; uint32_t n; uint32_t served; uint32_t rejected_not_allowlisted; } amni_nim_t;
void amni_nim_init(amni_nim_t* n);
uint32_t amni_nim_register(amni_nim_t* n, uint32_t model_id, uint32_t allowlisted);
uint32_t amni_nim_serve(amni_nim_t* n, uint32_t model_id);
#endif
