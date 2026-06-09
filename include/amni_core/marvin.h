#ifndef AMNI_CORE_MARVIN_H
#define AMNI_CORE_MARVIN_H
#include <stdint.h>
#define AMNI_MRV_MAX 16u
typedef struct { uint32_t task_id; uint32_t expected_type; } amni_mrv_task_t;
typedef struct { amni_mrv_task_t t[AMNI_MRV_MAX]; uint32_t n; uint32_t coerced; uint32_t rejected_type_mismatch; } amni_mrv_t;
void amni_mrv_init(amni_mrv_t* m);
uint32_t amni_mrv_register(amni_mrv_t* m, uint32_t task_id, uint32_t expected_type);
uint32_t amni_mrv_coerce(amni_mrv_t* m, uint32_t task_id, uint32_t observed_type);
#endif
