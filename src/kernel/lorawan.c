#include "amni_core/lorawan.h"
static void amlw_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_lorawan_init(amni_lorawan_t* l){ l->n_devs=0u; l->airtime_total=0u; l->rejected_duty_exceeded=0u; }
uint32_t amni_lorawan_join(amni_lorawan_t* l, const char* deveui, uint32_t budget){
  if(l->n_devs>=AMNI_LORAWAN_MAX_DEVS) return 0u;
  amni_lorawan_dev_t* d=&l->devs[l->n_devs++]; amlw_cp(d->deveui,deveui,24u); d->budget_ms=budget; d->transmits=0u; return 1u;
}
uint32_t amni_lorawan_transmit(amni_lorawan_t* l, uint32_t dix, uint32_t airtime_ms){
  if(dix>=l->n_devs) return 0u; amni_lorawan_dev_t* d=&l->devs[dix];
  if(d->budget_ms<airtime_ms){ ++l->rejected_duty_exceeded; return 0u; }
  d->budget_ms-=airtime_ms; ++d->transmits; l->airtime_total+=airtime_ms; return 1u;
}
uint32_t amni_lorawan_replenish(amni_lorawan_t* l, uint32_t dix, uint32_t add_ms){
  if(dix>=l->n_devs) return 0u; l->devs[dix].budget_ms+=add_ms; return 1u;
}
