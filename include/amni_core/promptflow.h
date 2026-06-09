#ifndef AMNI_CORE_PROMPTFLOW_H
#define AMNI_CORE_PROMPTFLOW_H
#include <stdint.h>
#define AMNI_PFL_MAX 32u
typedef struct { uint32_t node_id; uint32_t parent_id; uint32_t executed; } amni_pfl_node_t;
typedef struct { amni_pfl_node_t n[AMNI_PFL_MAX]; uint32_t count; uint32_t ran; uint32_t rejected_parent_pending; } amni_pfl_t;
void amni_pfl_init(amni_pfl_t* p);
uint32_t amni_pfl_add(amni_pfl_t* p, uint32_t node_id, uint32_t parent_id);
uint32_t amni_pfl_run(amni_pfl_t* p, uint32_t node_id);
#endif
