#ifndef AMNI_CORE_COMFYUI_H
#define AMNI_CORE_COMFYUI_H
#include <stdint.h>
#define AMNI_COMFY_MAX_NODES 32u
#define AMNI_COMFY_MAX_EDGES 32u
typedef struct { uint32_t id; uint32_t resolved; } amni_comfy_node_t;
typedef struct { uint32_t from; uint32_t to; } amni_comfy_edge_t;
typedef struct { amni_comfy_node_t nodes[AMNI_COMFY_MAX_NODES]; uint32_t n_nodes; amni_comfy_edge_t edges[AMNI_COMFY_MAX_EDGES]; uint32_t n_edges; uint32_t executed; uint32_t rejected_node_unresolved; } amni_comfy_t;
void amni_comfy_init(amni_comfy_t*);
uint32_t amni_comfy_add_node(amni_comfy_t*, uint32_t);
uint32_t amni_comfy_add_edge(amni_comfy_t*, uint32_t, uint32_t);
uint32_t amni_comfy_execute(amni_comfy_t*, uint32_t);
#endif
