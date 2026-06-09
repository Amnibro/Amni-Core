#ifndef AMNI_CORE_FLASHRANK_H
#define AMNI_CORE_FLASHRANK_H
#include <stdint.h>
typedef struct { uint32_t budget_ms; uint32_t served; uint32_t rejected_budget_exceeded; } amni_flr_t;
void amni_flr_init(amni_flr_t* f, uint32_t budget_ms);
uint32_t amni_flr_serve(amni_flr_t* f, uint32_t elapsed_ms);
#endif
