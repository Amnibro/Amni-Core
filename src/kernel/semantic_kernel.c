#include "amni_core/semantic_kernel.h"
void amni_sk_init(amni_sk_t* s, uint32_t allowlist_bitmap){ s->allowlist=allowlist_bitmap; s->invoked=0u; s->rejected_not_allowlisted=0u; }
uint32_t amni_sk_invoke(amni_sk_t* s, uint32_t plugin_bit){
  return (s->allowlist & plugin_bit) ? (++s->invoked, 1u) : (++s->rejected_not_allowlisted, 0u);
}
