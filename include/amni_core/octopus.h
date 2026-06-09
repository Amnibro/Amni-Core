#ifndef AMNI_CORE_OCTOPUS_H
#define AMNI_CORE_OCTOPUS_H
#include <stdint.h>
typedef struct { uint32_t channel_cap; uint32_t released; uint32_t rejected_channel_cap; } amni_ocg_t;
void amni_ocg_init(amni_ocg_t* o, uint32_t channel_cap);
uint32_t amni_ocg_release(amni_ocg_t* o, uint32_t channel_count);
#endif
