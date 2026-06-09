#ifndef AMNI_CORE_FLUX_CD_H
#define AMNI_CORE_FLUX_CD_H
#include <stdint.h>
typedef struct { uint32_t depth_cap; uint32_t reconciled; uint32_t rejected_kustomize_depth; } amni_fcg_t;
void amni_fcg_init(amni_fcg_t* f, uint32_t depth_cap);
uint32_t amni_fcg_reconcile(amni_fcg_t* f, uint32_t kustomize_depth);
#endif
