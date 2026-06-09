#include "amni_core/presidio.h"
void amni_psd_init(amni_psd_t* p, uint32_t sensitive_classes_bitmap){ p->sensitive_classes=sensitive_classes_bitmap; p->cleared=0u; p->rejected_sensitive_entity=0u; }
uint32_t amni_psd_scan(amni_psd_t* p, uint32_t detected_class_bit){
  return (p->sensitive_classes & detected_class_bit) ? (++p->rejected_sensitive_entity, 0u) : (++p->cleared, 1u);
}
