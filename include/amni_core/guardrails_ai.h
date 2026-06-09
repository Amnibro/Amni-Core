#ifndef AMNI_CORE_GUARDRAILS_AI_H
#define AMNI_CORE_GUARDRAILS_AI_H
#include <stdint.h>
#define AMNI_GRA_MAX 16u
typedef struct { uint32_t validator_id; uint32_t validator_hash; } amni_gra_val_t;
typedef struct { amni_gra_val_t v[AMNI_GRA_MAX]; uint32_t n; uint32_t passed; uint32_t rejected_validator_hash; } amni_gra_t;
void amni_gra_init(amni_gra_t* g);
uint32_t amni_gra_register(amni_gra_t* g, uint32_t validator_id, uint32_t validator_hash);
uint32_t amni_gra_validate(amni_gra_t* g, uint32_t validator_id, uint32_t observed_hash);
#endif
