#ifndef AMNI_CORE_HELICONE_H
#define AMNI_CORE_HELICONE_H
#include <stdint.h>
typedef struct { uint32_t last_request_id; uint32_t proxied; uint32_t rejected_request_id_regress; } amni_hlc_t;
void amni_hlc_init(amni_hlc_t* h);
uint32_t amni_hlc_proxy(amni_hlc_t* h, uint32_t request_id);
#endif
