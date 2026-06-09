#include "amni_core/llmwhisperer.h"
void amni_lwh_init(amni_lwh_t* l, uint32_t min_confidence){ l->min_confidence=min_confidence; l->accepted=0u; l->rejected_low_confidence=0u; }
uint32_t amni_lwh_ocr(amni_lwh_t* l, uint32_t observed_confidence){
  return (observed_confidence>=l->min_confidence) ? (++l->accepted, 1u) : (++l->rejected_low_confidence, 0u);
}
