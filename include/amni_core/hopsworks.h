#ifndef AMNI_CORE_HOPSWORKS_H
#define AMNI_CORE_HOPSWORKS_H
#include <stdint.h>
#define AMNI_HW_MAX 16u
typedef struct { uint32_t feat_id; uint32_t train_hash; uint32_t serve_hash; } amni_hw_feat_t;
typedef struct { amni_hw_feat_t f[AMNI_HW_MAX]; uint32_t n; uint32_t predicted; uint32_t rejected_train_serve_skew; } amni_hw_t;
void amni_hw_init(amni_hw_t* h);
uint32_t amni_hw_register(amni_hw_t* h, uint32_t feat_id, uint32_t train_hash);
uint32_t amni_hw_predict(amni_hw_t* h, uint32_t feat_id, uint32_t serve_hash);
#endif
