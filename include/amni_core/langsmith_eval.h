#ifndef AMNI_CORE_LANGSMITH_EVAL_H
#define AMNI_CORE_LANGSMITH_EVAL_H
#include <stdint.h>
typedef struct { uint32_t last_run_id; uint32_t recorded; uint32_t rejected_run_id_regress; } amni_lse_t;
void amni_lse_init(amni_lse_t* e);
uint32_t amni_lse_record(amni_lse_t* e, uint32_t run_id);
#endif
