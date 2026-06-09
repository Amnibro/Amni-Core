#include "amni_core/helicone.h"
void amni_hlc_init(amni_hlc_t* h){ h->last_request_id=0u; h->proxied=0u; h->rejected_request_id_regress=0u; }
uint32_t amni_hlc_proxy(amni_hlc_t* h, uint32_t request_id){
  return (request_id>h->last_request_id) ? (h->last_request_id=request_id, ++h->proxied, 1u) : (++h->rejected_request_id_regress, 0u);
}
