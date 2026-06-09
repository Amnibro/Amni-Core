#ifndef AMNI_CORE_NEMO_GUARDRAILS_H
#define AMNI_CORE_NEMO_GUARDRAILS_H
#include <stdint.h>
typedef struct { uint32_t allowed_rails; uint32_t passed; uint32_t rejected_rail_denied; } amni_ngd_t;
void amni_ngd_init(amni_ngd_t* n, uint32_t allowed_rails_bitmap);
uint32_t amni_ngd_check(amni_ngd_t* n, uint32_t rail_bit);
#endif
