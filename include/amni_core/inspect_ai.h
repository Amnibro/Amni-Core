#ifndef AMNI_CORE_INSPECT_AI_H
#define AMNI_CORE_INSPECT_AI_H
#include <stdint.h>
#define AMNI_IAI_MAX 32u
typedef struct { uint32_t ids[AMNI_IAI_MAX]; uint32_t n; uint32_t accepted; uint32_t rejected_sample_id_dup; } amni_iai_t;
void amni_iai_init(amni_iai_t* i);
uint32_t amni_iai_add(amni_iai_t* i, uint32_t sample_id);
#endif
