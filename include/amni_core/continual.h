#ifndef AMNI_CORE_CONTINUAL_H
#define AMNI_CORE_CONTINUAL_H
#include <stdint.h>
#define AMNI_CNT_MAX 16u
typedef struct { uint32_t model_id; uint32_t drift_threshold; } amni_cnt_model_t;
typedef struct { amni_cnt_model_t m[AMNI_CNT_MAX]; uint32_t n; uint32_t healthy; uint32_t rejected_drift_exceeded; } amni_cnt_t;
void amni_cnt_init(amni_cnt_t* c);
uint32_t amni_cnt_register(amni_cnt_t* c, uint32_t model_id, uint32_t drift_threshold);
uint32_t amni_cnt_score(amni_cnt_t* c, uint32_t model_id, uint32_t observed_drift);
#endif
