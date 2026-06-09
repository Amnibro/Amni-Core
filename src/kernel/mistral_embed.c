#include "amni_core/mistral_embed.h"
void amni_mste_init(amni_mste_t* m, uint32_t allowed_modality){ m->allowed_modality=allowed_modality; m->embedded=0u; m->rejected_modality_mismatch=0u; }
uint32_t amni_mste_embed(amni_mste_t* m, uint32_t observed_modality){
  return (observed_modality==m->allowed_modality) ? (++m->embedded, 1u) : (++m->rejected_modality_mismatch, 0u);
}
