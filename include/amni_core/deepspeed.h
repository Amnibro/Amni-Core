#ifndef AMNI_CORE_DEEPSPEED_H
#define AMNI_CORE_DEEPSPEED_H
#include <stdint.h>
#define AMNI_DS_MAX 16u
typedef struct { uint32_t job_id; uint32_t zero_stage; } amni_ds_job_t;
typedef struct { amni_ds_job_t j[AMNI_DS_MAX]; uint32_t n; uint32_t stepped; uint32_t rejected_stage_regress; } amni_ds_t;
void amni_ds_init(amni_ds_t* d);
uint32_t amni_ds_start(amni_ds_t* d, uint32_t job_id, uint32_t zero_stage);
uint32_t amni_ds_transition(amni_ds_t* d, uint32_t job_id, uint32_t new_stage);
#endif
