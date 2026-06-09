#ifndef AMNI_CORE_LLMWHISPERER_H
#define AMNI_CORE_LLMWHISPERER_H
#include <stdint.h>
typedef struct { uint32_t min_confidence; uint32_t accepted; uint32_t rejected_low_confidence; } amni_lwh_t;
void amni_lwh_init(amni_lwh_t* l, uint32_t min_confidence);
uint32_t amni_lwh_ocr(amni_lwh_t* l, uint32_t observed_confidence);
#endif
