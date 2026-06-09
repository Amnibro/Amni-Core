#ifndef AMNI_CORE_RABBITMQ_EXCHANGE_H
#define AMNI_CORE_RABBITMQ_EXCHANGE_H
#include <stdint.h>
#define AMNI_RMQX_MAX_BINDINGS 16u
typedef struct { uint32_t exchange; uint32_t routing_key; uint32_t queue; } amni_rmqx_binding_t;
typedef struct { amni_rmqx_binding_t bindings[AMNI_RMQX_MAX_BINDINGS]; uint32_t n_bindings; uint32_t routed; uint32_t rejected_binding_unresolved; } amni_rmqx_t;
void amni_rmqx_init(amni_rmqx_t*);
uint32_t amni_rmqx_bind(amni_rmqx_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_rmqx_route(amni_rmqx_t*, uint32_t, uint32_t);
#endif
