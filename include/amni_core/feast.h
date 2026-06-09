#ifndef AMNI_CORE_FEAST_H
#define AMNI_CORE_FEAST_H
#include <stdint.h>
#define AMNI_FST_MAX 16u
typedef struct { uint32_t feat_id; uint32_t online_ver; uint32_t offline_ver; } amni_fst_feat_t;
typedef struct { amni_fst_feat_t f[AMNI_FST_MAX]; uint32_t n; uint32_t served; uint32_t rejected_store_divergence; } amni_fst_t;
void amni_fst_init(amni_fst_t* f);
uint32_t amni_fst_register(amni_fst_t* f, uint32_t feat_id);
uint32_t amni_fst_materialize(amni_fst_t* f, uint32_t feat_id, uint32_t online_ver, uint32_t offline_ver);
uint32_t amni_fst_serve(amni_fst_t* f, uint32_t feat_id);
#endif
