#ifndef AMNI_CORE_MOSQUITTO_H
#define AMNI_CORE_MOSQUITTO_H
#include <stdint.h>
#define AMNI_MOSQ_MAX_TOPICS 16u
#define AMNI_MOSQ_MAX_SUBS 8u
typedef struct { char name[64]; uint32_t subs[AMNI_MOSQ_MAX_SUBS]; uint32_t n_subs; uint32_t msgs; } amni_mosq_topic_t;
typedef struct { amni_mosq_topic_t topics[AMNI_MOSQ_MAX_TOPICS]; uint32_t n_topics; uint32_t pubs_total; uint32_t fanouts_total; uint32_t rejected_topic_full; } amni_mosq_t;
void amni_mosq_init(amni_mosq_t*);
uint32_t amni_mosq_topic(amni_mosq_t*, const char*);
uint32_t amni_mosq_subscribe(amni_mosq_t*, uint32_t, uint32_t);
uint32_t amni_mosq_publish(amni_mosq_t*, uint32_t);
#endif
