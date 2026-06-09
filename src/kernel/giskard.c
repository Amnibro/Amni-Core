#include "amni_core/giskard.h"
void amni_gsk_init(amni_gsk_t* g, uint32_t allowed_classes_bitmap){ g->allowed_classes=allowed_classes_bitmap; g->scanned=0u; g->rejected_class_denied=0u; }
uint32_t amni_gsk_scan(amni_gsk_t* g, uint32_t detected_class_bit){
  return (g->allowed_classes & detected_class_bit) ? (++g->scanned, 1u) : (++g->rejected_class_denied, 0u);
}
