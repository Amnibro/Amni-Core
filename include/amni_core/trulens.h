#ifndef AMNI_CORE_TRULENS_H
#define AMNI_CORE_TRULENS_H
#include <stdint.h>
#define AMNI_TRL_MAX 16u
typedef struct { uint32_t feedback_id; uint32_t record_id; } amni_trl_bind_t;
typedef struct { amni_trl_bind_t b[AMNI_TRL_MAX]; uint32_t n; uint32_t evaluated; uint32_t rejected_feedback_unbound; } amni_trl_t;
void amni_trl_init(amni_trl_t* t);
uint32_t amni_trl_bind(amni_trl_t* t, uint32_t feedback_id, uint32_t record_id);
uint32_t amni_trl_eval(amni_trl_t* t, uint32_t feedback_id, uint32_t record_id);
#endif
