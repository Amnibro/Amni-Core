#ifndef AMNI_CORE_SCYLLA_H
#define AMNI_CORE_SCYLLA_H
#include <stdint.h>
#define AMNI_SCYLLA_MAX_VNODES 16u
typedef struct { uint32_t token_start; uint32_t token_end; uint32_t node_id; } amni_scylla_vnode_t;
typedef struct { amni_scylla_vnode_t vnodes[AMNI_SCYLLA_MAX_VNODES]; uint32_t n_vnodes; uint32_t routed; uint32_t rejected_out_of_range; } amni_scylla_t;
void amni_scylla_init(amni_scylla_t*);
uint32_t amni_scylla_assign(amni_scylla_t*, uint32_t, uint32_t, uint32_t);
uint32_t amni_scylla_route(amni_scylla_t*, uint32_t);
#endif
