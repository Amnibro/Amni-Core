#ifndef AMNI_CORE_OPENLLMETRY_H
#define AMNI_CORE_OPENLLMETRY_H
#include <stdint.h>
#define AMNI_OLL_STATUS_UNSET 0u
#define AMNI_OLL_STATUS_OK    1u
#define AMNI_OLL_STATUS_ERROR 2u
typedef struct { uint32_t exported; uint32_t rejected_status_invalid; } amni_oll_t;
void amni_oll_init(amni_oll_t* o);
uint32_t amni_oll_export(amni_oll_t* o, uint32_t status);
#endif
