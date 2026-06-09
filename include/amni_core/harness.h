#ifndef AMNI_CORE_HARNESS_H
#define AMNI_CORE_HARNESS_H
#include <stdint.h>
typedef struct { uint32_t step_cap; uint32_t deployed; uint32_t rejected_step_cap; } amni_hsg_t;
void amni_hsg_init(amni_hsg_t* h, uint32_t step_cap);
uint32_t amni_hsg_step(amni_hsg_t* h, uint32_t step_count);
#endif
