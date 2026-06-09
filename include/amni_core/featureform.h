#ifndef AMNI_CORE_FEATUREFORM_H
#define AMNI_CORE_FEATUREFORM_H
#include <stdint.h>
#define AMNI_FF_MAX 16u
typedef struct { uint32_t feat_id; uint32_t parent_id; uint32_t depth; } amni_ff_node_t;
typedef struct { amni_ff_node_t n[AMNI_FF_MAX]; uint32_t cnt; uint32_t max_depth; uint32_t registered; uint32_t rejected_lineage_depth; } amni_ff_t;
void amni_ff_init(amni_ff_t* f, uint32_t max_depth);
uint32_t amni_ff_register(amni_ff_t* f, uint32_t feat_id, uint32_t parent_id);
#endif
