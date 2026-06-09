#ifndef AMNI_CORE_PROMPTFOO_H
#define AMNI_CORE_PROMPTFOO_H
#include <stdint.h>
#define AMNI_PFO_MAX 32u
typedef struct { uint32_t row_id; uint32_t completed; } amni_pfo_row_t;
typedef struct { amni_pfo_row_t r[AMNI_PFO_MAX]; uint32_t n; uint32_t reported; uint32_t rejected_row_pending; } amni_pfo_t;
void amni_pfo_init(amni_pfo_t* p);
uint32_t amni_pfo_add(amni_pfo_t* p, uint32_t row_id);
uint32_t amni_pfo_complete(amni_pfo_t* p, uint32_t row_id);
uint32_t amni_pfo_report(amni_pfo_t* p, uint32_t row_id);
#endif
