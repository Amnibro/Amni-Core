#ifndef AMNI_CORE_DEEPEVAL_H
#define AMNI_CORE_DEEPEVAL_H
#include <stdint.h>
#define AMNI_DVE_MAX 16u
typedef struct { uint32_t suite_id; uint32_t min_ratio_pct; } amni_dve_suite_t;
typedef struct { amni_dve_suite_t s[AMNI_DVE_MAX]; uint32_t n; uint32_t passed; uint32_t rejected_ratio_below; } amni_dve_t;
void amni_dve_init(amni_dve_t* d);
uint32_t amni_dve_register(amni_dve_t* d, uint32_t suite_id, uint32_t min_ratio_pct);
uint32_t amni_dve_run(amni_dve_t* d, uint32_t suite_id, uint32_t pass_count, uint32_t total);
#endif
