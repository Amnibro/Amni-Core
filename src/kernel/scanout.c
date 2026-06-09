#include "amni_core/scanout.h"
int amni_scanout_init(amni_scanout_t* s, uint32_t* fb, uint32_t w, uint32_t h){
    if(!s||!fb||w==0u||h==0u||w>16384u||h>16384u)return 0;
    s->fb=fb;s->w=w;s->h=h;s->pitch=w*4u;s->active=1u;s->presents=0u;
    return 1;
}
int amni_scanout_present(amni_scanout_t* s){
    if(!s||!s->active)return 0;
    s->presents++;
    return 1;
}
int amni_scanout_shutdown(amni_scanout_t* s){
    if(!s)return 0;
    s->active=0u;
    return 1;
}
