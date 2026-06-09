#ifndef AMNI_CORE_HAYSTACK_H
#define AMNI_CORE_HAYSTACK_H
#include <stdint.h>
#define AMNI_HS_MAX_COMPONENTS 16u
#define AMNI_HS_MAX_EDGES 16u
typedef struct { uint32_t id; } amni_hs_comp_t;
typedef struct { uint32_t from; uint32_t to; } amni_hs_edge_t;
typedef struct { amni_hs_comp_t comps[AMNI_HS_MAX_COMPONENTS]; uint32_t n_comps; amni_hs_edge_t edges[AMNI_HS_MAX_EDGES]; uint32_t n_edges; uint32_t runs; uint32_t rejected_component_missing; } amni_hs_t;
void amni_hs_init(amni_hs_t*);
uint32_t amni_hs_add_component(amni_hs_t*, uint32_t);
uint32_t amni_hs_connect(amni_hs_t*, uint32_t, uint32_t);
uint32_t amni_hs_run(amni_hs_t*);
#endif
