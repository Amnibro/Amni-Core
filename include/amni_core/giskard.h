#ifndef AMNI_CORE_GISKARD_H
#define AMNI_CORE_GISKARD_H
#include <stdint.h>
typedef struct { uint32_t allowed_classes; uint32_t scanned; uint32_t rejected_class_denied; } amni_gsk_t;
void amni_gsk_init(amni_gsk_t* g, uint32_t allowed_classes_bitmap);
uint32_t amni_gsk_scan(amni_gsk_t* g, uint32_t detected_class_bit);
#endif
