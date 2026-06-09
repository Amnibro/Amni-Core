#ifndef AMNI_CORE_COAP_H
#define AMNI_CORE_COAP_H
#include <stdint.h>
#define AMNI_COAP_MAX_EPS 16u
#define AMNI_COAP_MAX_MSGS 32u
typedef struct { uint32_t mid; uint32_t confirmable; uint32_t acked; } amni_coap_msg_t;
typedef struct { char path[64]; amni_coap_msg_t msgs[AMNI_COAP_MAX_MSGS]; uint32_t n_msgs; } amni_coap_ep_t;
typedef struct { amni_coap_ep_t eps[AMNI_COAP_MAX_EPS]; uint32_t n_eps; uint32_t acks_total; uint32_t rejected_not_confirmed; } amni_coap_t;
void amni_coap_init(amni_coap_t*);
uint32_t amni_coap_endpoint(amni_coap_t*, const char*);
uint32_t amni_coap_send(amni_coap_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_coap_ack(amni_coap_t*, uint32_t, uint32_t);
uint32_t amni_coap_fetch(amni_coap_t*, uint32_t, uint32_t);
#endif
