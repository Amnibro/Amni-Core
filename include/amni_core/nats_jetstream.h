#ifndef AMNI_CORE_NATS_JETSTREAM_H
#define AMNI_CORE_NATS_JETSTREAM_H
#include <stdint.h>
#define AMNI_NJS_MAX_MSGS 32u
typedef struct { uint32_t seq; uint32_t acked; } amni_njs_msg_t;
typedef struct { amni_njs_msg_t msgs[AMNI_NJS_MAX_MSGS]; uint32_t n_msgs; uint32_t next_seq; uint32_t delivered; uint32_t rejected_ack_missing; } amni_njs_t;
void amni_njs_init(amni_njs_t*);
uint32_t amni_njs_publish(amni_njs_t*);
uint32_t amni_njs_ack(amni_njs_t*, uint32_t);
uint32_t amni_njs_deliver(amni_njs_t*, uint32_t);
#endif
