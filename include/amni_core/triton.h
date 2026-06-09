#ifndef AMNI_CORE_TRITON_H
#define AMNI_CORE_TRITON_H
#include <stdint.h>
#define AMNI_TRI_MAX 16u
typedef struct { uint32_t model_id; uint32_t vram_budget; uint32_t vram_used; } amni_tri_model_t;
typedef struct { amni_tri_model_t m[AMNI_TRI_MAX]; uint32_t n; uint32_t loaded; uint32_t rejected_vram_budget; } amni_tri_t;
void amni_tri_init(amni_tri_t* t);
uint32_t amni_tri_register(amni_tri_t* t, uint32_t model_id, uint32_t vram_budget);
uint32_t amni_tri_load(amni_tri_t* t, uint32_t model_id, uint32_t need_bytes);
#endif
