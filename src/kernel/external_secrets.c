#include "amni_core/external_secrets.h"
void amni_esg_init(amni_esg_t* e, uint32_t min_ms, uint32_t max_ms){ e->min_ms=min_ms; e->max_ms=max_ms; e->refreshed=0u; e->rejected_refresh_interval=0u; }
uint32_t amni_esg_refresh(amni_esg_t* e, uint32_t interval_ms){
  return (interval_ms>=e->min_ms && interval_ms<=e->max_ms) ? (++e->refreshed, 1u) : (++e->rejected_refresh_interval, 0u);
}
