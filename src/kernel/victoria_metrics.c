#include "amni_core/victoria_metrics.h"
void amni_vm_init(amni_vm_t* v){ v->n=0u; v->stored=0u; v->rejected_poor_compression=0u; }
uint32_t amni_vm_commit(amni_vm_t* v, uint32_t series_id, uint32_t raw, uint32_t compressed, uint32_t min_ratio_x10){
  if(v->n>=AMNI_VM_MAX || compressed==0u){ ++v->rejected_poor_compression; return 0u; }
  uint32_t ratio_x10=(raw*10u)/compressed;
  if(ratio_x10<min_ratio_x10){ ++v->rejected_poor_compression; return 0u; }
  v->s[v->n].series_id=series_id; v->s[v->n].raw_bytes=raw; v->s[v->n].compressed_bytes=compressed; ++v->n; ++v->stored; return 1u;
}
