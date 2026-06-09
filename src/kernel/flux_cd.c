#include "amni_core/flux_cd.h"
void amni_fcg_init(amni_fcg_t* f, uint32_t depth_cap){ f->depth_cap=depth_cap; f->reconciled=0u; f->rejected_kustomize_depth=0u; }
uint32_t amni_fcg_reconcile(amni_fcg_t* f, uint32_t kustomize_depth){
  return (kustomize_depth>0u && kustomize_depth<=f->depth_cap) ? (++f->reconciled, 1u) : (++f->rejected_kustomize_depth, 0u);
}
