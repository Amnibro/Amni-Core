#ifndef AMNI_CORE_SCANOUT_H
#define AMNI_CORE_SCANOUT_H
#include <stdint.h>
typedef struct{
    uint32_t* fb;
    uint32_t w;
    uint32_t h;
    uint32_t pitch;
    uint32_t active;
    uint64_t presents;
}amni_scanout_t;
int amni_scanout_init(amni_scanout_t* s, uint32_t* fb, uint32_t w, uint32_t h);
int amni_scanout_present(amni_scanout_t* s);
int amni_scanout_shutdown(amni_scanout_t* s);
#endif
