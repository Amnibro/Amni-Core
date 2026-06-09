#ifndef AMNI_CORE_MISTRAL_EMBED_H
#define AMNI_CORE_MISTRAL_EMBED_H
#include <stdint.h>
#define AMNI_MSTE_MODALITY_TEXT 1u
#define AMNI_MSTE_MODALITY_CODE 2u
typedef struct { uint32_t allowed_modality; uint32_t embedded; uint32_t rejected_modality_mismatch; } amni_mste_t;
void amni_mste_init(amni_mste_t* m, uint32_t allowed_modality);
uint32_t amni_mste_embed(amni_mste_t* m, uint32_t observed_modality);
#endif
