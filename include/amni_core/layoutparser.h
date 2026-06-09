#ifndef AMNI_CORE_LAYOUTPARSER_H
#define AMNI_CORE_LAYOUTPARSER_H
#include <stdint.h>
typedef struct { uint32_t page_w; uint32_t page_h; uint32_t parsed; uint32_t rejected_bbox_out_of_bounds; } amni_lpr_t;
void amni_lpr_init(amni_lpr_t* p, uint32_t page_w, uint32_t page_h);
uint32_t amni_lpr_add(amni_lpr_t* p, uint32_t x, uint32_t y, uint32_t w, uint32_t h);
#endif
