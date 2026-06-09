#ifndef AMNI_CORE_FLINK_JOBMGR_H
#define AMNI_CORE_FLINK_JOBMGR_H
#include <stdint.h>
#define AMNI_FJM_MAX_SLOTS 16u
typedef struct { uint32_t job_id; uint32_t task_id; } amni_fjm_slot_t;
typedef struct { amni_fjm_slot_t slots[AMNI_FJM_MAX_SLOTS]; uint32_t n_slots; uint32_t cap; uint32_t assigned; uint32_t rejected_slot_exhausted; } amni_fjm_t;
void amni_fjm_init(amni_fjm_t*, uint32_t);
uint32_t amni_fjm_assign(amni_fjm_t*, uint32_t, uint32_t);
uint32_t amni_fjm_release(amni_fjm_t*, uint32_t);
#endif
