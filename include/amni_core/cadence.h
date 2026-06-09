#ifndef AMNI_CORE_CADENCE_H
#define AMNI_CORE_CADENCE_H
#include <stdint.h>
#define AMNI_CADENCE_MAX_DECISIONS 16u
typedef struct { uint32_t decision_id; uint32_t deadline; } amni_cadence_dec_t;
typedef struct { amni_cadence_dec_t decs[AMNI_CADENCE_MAX_DECISIONS]; uint32_t n_decs; uint32_t now; uint32_t completed; uint32_t rejected_decision_timeout; } amni_cadence_t;
void amni_cadence_init(amni_cadence_t*);
uint32_t amni_cadence_issue(amni_cadence_t*, uint32_t, uint32_t);
uint32_t amni_cadence_advance(amni_cadence_t*, uint32_t);
uint32_t amni_cadence_complete(amni_cadence_t*, uint32_t);
#endif
