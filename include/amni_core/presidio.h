#ifndef AMNI_CORE_PRESIDIO_H
#define AMNI_CORE_PRESIDIO_H
#include <stdint.h>
typedef struct { uint32_t sensitive_classes; uint32_t cleared; uint32_t rejected_sensitive_entity; } amni_psd_t;
void amni_psd_init(amni_psd_t* p, uint32_t sensitive_classes_bitmap);
uint32_t amni_psd_scan(amni_psd_t* p, uint32_t detected_class_bit);
#endif
