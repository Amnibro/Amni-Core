#ifndef AMNI_CORE_WEAVIATE_H
#define AMNI_CORE_WEAVIATE_H
#include <stdint.h>
#define AMNI_WVT_MAX_CLASSES 8u
#define AMNI_WVT_MAX_OBJS 32u
typedef struct { char name[32]; uint32_t n_objs; } amni_wvt_class_t;
typedef struct { amni_wvt_class_t classes[AMNI_WVT_MAX_CLASSES]; uint32_t n_classes; uint32_t adds; uint32_t rejected_class_unknown; } amni_wvt_t;
void amni_wvt_init(amni_wvt_t*);
uint32_t amni_wvt_define_class(amni_wvt_t*, const char*);
uint32_t amni_wvt_add_object(amni_wvt_t*, const char*);
#endif
