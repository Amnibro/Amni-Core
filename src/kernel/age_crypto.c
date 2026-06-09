#include "amni_core/age_crypto.h"
void amni_age_init(amni_age_t* a){ a->n_cts=0u; a->decrypts=0u; a->rejected_no_recipient=0u; }
uint32_t amni_age_encrypt(amni_age_t* a, uint32_t payload, const uint32_t* recips, uint32_t n_recips){
  if(a->n_cts>=AMNI_AGE_MAX_CTS) return 0u;
  if(n_recips>AMNI_AGE_MAX_RECIPS) return 0u;
  amni_age_ct_t* c=&a->cts[a->n_cts++]; c->payload=payload; c->n_recips=n_recips;
  for(uint32_t i=0u;i<n_recips;++i) c->recipients[i]=recips[i];
  return 1u;
}
uint32_t amni_age_decrypt(amni_age_t* a, uint32_t ctix, uint32_t identity){
  if(ctix>=a->n_cts) return 0u; amni_age_ct_t* c=&a->cts[ctix];
  for(uint32_t i=0u;i<c->n_recips;++i) if(c->recipients[i]==identity){ ++a->decrypts; return c->payload; }
  ++a->rejected_no_recipient; return 0u;
}
