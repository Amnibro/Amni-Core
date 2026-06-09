#ifndef AMNI_CORE_RAY_SERVE_H
#define AMNI_CORE_RAY_SERVE_H
#include <stdint.h>
#define AMNI_RSV_MAX 16u
typedef struct { uint32_t dep_id; uint32_t target_replicas; uint32_t live_replicas; } amni_rsv_dep_t;
typedef struct { amni_rsv_dep_t d[AMNI_RSV_MAX]; uint32_t n; uint32_t routed; uint32_t rejected_replica_shortfall; } amni_rsv_t;
void amni_rsv_init(amni_rsv_t* r);
uint32_t amni_rsv_declare(amni_rsv_t* r, uint32_t dep_id, uint32_t target_replicas, uint32_t live_replicas);
uint32_t amni_rsv_route(amni_rsv_t* r, uint32_t dep_id);
#endif
