#ifndef AMNI_CORE_CODEFRESH_H
#define AMNI_CORE_CODEFRESH_H
#include <stdint.h>
typedef struct { uint32_t concurrency_cap; uint32_t executed; uint32_t rejected_concurrency_cap; } amni_cfg_t;
void amni_cfg_init(amni_cfg_t* c, uint32_t concurrency_cap);
uint32_t amni_cfg_step(amni_cfg_t* c, uint32_t concurrent_steps);
#endif
