#ifndef AMNI_CORE_TIGERGRAPH_H
#define AMNI_CORE_TIGERGRAPH_H
#include <stdint.h>
#define AMNI_TGR_MAX 16u
typedef struct { uint32_t acc_id; uint32_t cap; uint32_t size; } amni_tgr_acc_t;
typedef struct { amni_tgr_acc_t a[AMNI_TGR_MAX]; uint32_t n; uint32_t accumulated; uint32_t rejected_cardinality_cap; } amni_tgr_t;
void amni_tgr_init(amni_tgr_t* t);
uint32_t amni_tgr_create(amni_tgr_t* t, uint32_t acc_id, uint32_t cap);
uint32_t amni_tgr_accumulate(amni_tgr_t* t, uint32_t acc_id);
#endif
