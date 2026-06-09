#ifndef AMNI_CORE_SEALED_SECRETS_H
#define AMNI_CORE_SEALED_SECRETS_H
#include <stdint.h>
typedef struct { uint32_t ns_cap; uint32_t sealed; uint32_t rejected_ns_cap; } amni_ssg_t;
void amni_ssg_init(amni_ssg_t* s, uint32_t ns_cap);
uint32_t amni_ssg_seal(amni_ssg_t* s, uint32_t ns_count);
#endif
