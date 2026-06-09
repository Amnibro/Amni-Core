#ifndef AMNI_CORE_DGRAPH_H
#define AMNI_CORE_DGRAPH_H
#include <stdint.h>
#define AMNI_DG_MAX 16u
typedef struct { uint32_t pred_id; uint32_t type_tag; } amni_dg_pred_t;
typedef struct { amni_dg_pred_t p[AMNI_DG_MAX]; uint32_t n; uint32_t asserted; uint32_t rejected_predicate_type; } amni_dg_t;
void amni_dg_init(amni_dg_t* d);
uint32_t amni_dg_schema(amni_dg_t* d, uint32_t pred_id, uint32_t type_tag);
uint32_t amni_dg_assert(amni_dg_t* d, uint32_t pred_id, uint32_t type_tag);
#endif
