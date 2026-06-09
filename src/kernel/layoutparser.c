#include "amni_core/layoutparser.h"
void amni_lpr_init(amni_lpr_t* p, uint32_t page_w, uint32_t page_h){ p->page_w=page_w; p->page_h=page_h; p->parsed=0u; p->rejected_bbox_out_of_bounds=0u; }
uint32_t amni_lpr_add(amni_lpr_t* p, uint32_t x, uint32_t y, uint32_t w, uint32_t h){
  return ((x+w)<=p->page_w && (y+h)<=p->page_h) ? (++p->parsed, 1u) : (++p->rejected_bbox_out_of_bounds, 0u);
}
