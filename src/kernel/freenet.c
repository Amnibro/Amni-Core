#include "amni_core/freenet.h"
void amni_freenet_init(amni_freenet_t* f){ for(uint32_t i=0u;i<AMNI_FREENET_SLOTS;++i){ f->slots[i].key=0u; f->slots[i].valid=0u; } f->fetches=0u; f->inserts=0u; f->rejected_htl_zero=0u; }
uint32_t amni_freenet_insert(amni_freenet_t* f, uint32_t key, uint32_t htl){
  if(htl==0u){ ++f->rejected_htl_zero; return 0u; }
  uint32_t idx=key%AMNI_FREENET_SLOTS;
  f->slots[idx].key=key; f->slots[idx].valid=1u; ++f->inserts; return 1u;
}
uint32_t amni_freenet_fetch(amni_freenet_t* f, uint32_t key, uint32_t htl){
  if(htl==0u){ ++f->rejected_htl_zero; return 0u; }
  uint32_t idx=key%AMNI_FREENET_SLOTS;
  if(!f->slots[idx].valid || f->slots[idx].key!=key) return 0u;
  ++f->fetches; return 1u;
}
