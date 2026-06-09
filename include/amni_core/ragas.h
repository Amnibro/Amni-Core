#ifndef AMNI_CORE_RAGAS_H
#define AMNI_CORE_RAGAS_H
#include <stdint.h>
#define AMNI_RGS_MAX 16u
typedef struct { uint32_t metric_id; uint32_t max_score; } amni_rgs_metric_t;
typedef struct { amni_rgs_metric_t m[AMNI_RGS_MAX]; uint32_t n; uint32_t accepted; uint32_t rejected_score_exceeded; } amni_rgs_t;
void amni_rgs_init(amni_rgs_t* r);
uint32_t amni_rgs_register(amni_rgs_t* r, uint32_t metric_id, uint32_t max_score);
uint32_t amni_rgs_score(amni_rgs_t* r, uint32_t metric_id, uint32_t observed_score);
#endif
