#ifndef AMNI_CORE_NOMAD_H
#define AMNI_CORE_NOMAD_H
#include <stdint.h>
#define AMNI_NOMAD_MAX_NODES 16u
typedef struct { uint32_t node_id; uint32_t capabilities; } amni_nomad_node_t;
typedef struct { amni_nomad_node_t nodes[AMNI_NOMAD_MAX_NODES]; uint32_t n_nodes; uint32_t allocated; uint32_t rejected_constraint_unmet; } amni_nomad_t;
void amni_nomad_init(amni_nomad_t*);
uint32_t amni_nomad_register(amni_nomad_t*, uint32_t, uint32_t);
uint32_t amni_nomad_alloc(amni_nomad_t*, uint32_t, uint32_t);
#endif
