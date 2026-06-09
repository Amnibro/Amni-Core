#ifndef AMNI_CORE_PREFECT_H
#define AMNI_CORE_PREFECT_H
#include <stdint.h>
#define AMNI_PREFECT_MAX_RUNS 16u
#define AMNI_PREFECT_PENDING 0u
#define AMNI_PREFECT_RUNNING 1u
#define AMNI_PREFECT_COMPLETED 2u
#define AMNI_PREFECT_FAILED 3u
typedef struct { uint32_t run_id; uint32_t state; } amni_prefect_run_t;
typedef struct { amni_prefect_run_t runs[AMNI_PREFECT_MAX_RUNS]; uint32_t n_runs; uint32_t transitions; uint32_t rejected_invalid_transition; } amni_prefect_t;
void amni_prefect_init(amni_prefect_t*);
uint32_t amni_prefect_create(amni_prefect_t*, uint32_t);
uint32_t amni_prefect_transition(amni_prefect_t*, uint32_t, uint32_t);
#endif
