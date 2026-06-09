#include "amni_core/argo_cd.h"
void amni_acg_init(amni_acg_t* a, uint32_t wave_cap){ a->wave_cap=wave_cap; a->synced=0u; a->rejected_sync_wave=0u; }
uint32_t amni_acg_sync(amni_acg_t* a, uint32_t wave_idx){
  return (wave_idx>0u && wave_idx<=a->wave_cap) ? (++a->synced, 1u) : (++a->rejected_sync_wave, 0u);
}
