#ifndef AMNI_CORE_HIVEMQ_H
#define AMNI_CORE_HIVEMQ_H
#include <stdint.h>
#define AMNI_HIVEMQ_MAX_SESSIONS 16u
typedef struct { char client[64]; uint32_t keepalive; uint32_t counter; uint32_t expired; } amni_hivemq_session_t;
typedef struct { amni_hivemq_session_t sessions[AMNI_HIVEMQ_MAX_SESSIONS]; uint32_t n_sessions; uint32_t pubs_accepted; uint32_t rejected_session_expired; } amni_hivemq_t;
void amni_hivemq_init(amni_hivemq_t*);
uint32_t amni_hivemq_connect(amni_hivemq_t*, const char*, uint32_t);
uint32_t amni_hivemq_ping(amni_hivemq_t*, uint32_t);
uint32_t amni_hivemq_tick(amni_hivemq_t*);
uint32_t amni_hivemq_publish(amni_hivemq_t*, uint32_t);
#endif
