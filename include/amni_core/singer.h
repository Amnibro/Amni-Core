#ifndef AMNI_CORE_SINGER_H
#define AMNI_CORE_SINGER_H
#include <stdint.h>
#define AMNI_SNG_REC 1u
#define AMNI_SNG_STATE 2u
typedef struct { uint32_t last_kind; uint32_t records; uint32_t states; uint32_t rejected_kind_out_of_order; } amni_sng_t;
void amni_sng_init(amni_sng_t* s);
uint32_t amni_sng_emit(amni_sng_t* s, uint32_t kind);
#endif
