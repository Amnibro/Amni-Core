#ifndef AMNI_CORE_JANUSGRAPH_H
#define AMNI_CORE_JANUSGRAPH_H
#include <stdint.h>
#define AMNI_JG_MAX_STEPS 32u
typedef struct { uint32_t step_limit; uint32_t executed; uint32_t rejected_step_limit_exceeded; } amni_jg_t;
void amni_jg_init(amni_jg_t* j, uint32_t step_limit);
uint32_t amni_jg_traverse(amni_jg_t* j, uint32_t steps);
#endif
