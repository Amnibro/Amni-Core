#ifndef AMNI_CORE_ZIGBEE_H
#define AMNI_CORE_ZIGBEE_H
#include <stdint.h>
#define AMNI_ZIGBEE_MAX_EPS 16u
#define AMNI_ZIGBEE_MAX_BINDS 32u
typedef struct { uint32_t src; uint32_t dst; uint32_t cluster; } amni_zigbee_bind_t;
typedef struct { uint32_t addr; uint32_t profile; } amni_zigbee_ep_t;
typedef struct { amni_zigbee_ep_t eps[AMNI_ZIGBEE_MAX_EPS]; uint32_t n_eps; amni_zigbee_bind_t binds[AMNI_ZIGBEE_MAX_BINDS]; uint32_t n_binds; uint32_t cmds_sent; uint32_t rejected_not_bound; } amni_zigbee_t;
void amni_zigbee_init(amni_zigbee_t*);
uint32_t amni_zigbee_join(amni_zigbee_t*, uint32_t, uint32_t);
uint32_t amni_zigbee_bind(amni_zigbee_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_zigbee_send_cluster(amni_zigbee_t*, uint32_t, uint32_t, uint32_t);
#endif
