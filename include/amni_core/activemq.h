#ifndef AMNI_CORE_ACTIVEMQ_H
#define AMNI_CORE_ACTIVEMQ_H
#include <stdint.h>
#define AMNI_AMQ_MAX_SUBS 16u
typedef struct { uint32_t sub_id; uint32_t selector; } amni_amq_sub_t;
typedef struct { amni_amq_sub_t subs[AMNI_AMQ_MAX_SUBS]; uint32_t n_subs; uint32_t delivered; uint32_t rejected_selector_mismatch; } amni_amq_t;
void amni_amq_init(amni_amq_t*);
uint32_t amni_amq_subscribe(amni_amq_t*, uint32_t, uint32_t);
uint32_t amni_amq_send(amni_amq_t*, uint32_t, uint32_t);
#endif
