#ifndef AMNI_CORE_LORAWAN_H
#define AMNI_CORE_LORAWAN_H
#include <stdint.h>
#define AMNI_LORAWAN_MAX_DEVS 16u
typedef struct { char deveui[24]; uint32_t budget_ms; uint32_t transmits; } amni_lorawan_dev_t;
typedef struct { amni_lorawan_dev_t devs[AMNI_LORAWAN_MAX_DEVS]; uint32_t n_devs; uint32_t airtime_total; uint32_t rejected_duty_exceeded; } amni_lorawan_t;
void amni_lorawan_init(amni_lorawan_t*);
uint32_t amni_lorawan_join(amni_lorawan_t*, const char*, uint32_t);
uint32_t amni_lorawan_transmit(amni_lorawan_t*, uint32_t, uint32_t);
uint32_t amni_lorawan_replenish(amni_lorawan_t*, uint32_t, uint32_t);
#endif
