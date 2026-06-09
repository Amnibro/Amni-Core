#ifndef AMNI_CORE_EXTERNAL_SECRETS_H
#define AMNI_CORE_EXTERNAL_SECRETS_H
#include <stdint.h>
typedef struct { uint32_t min_ms; uint32_t max_ms; uint32_t refreshed; uint32_t rejected_refresh_interval; } amni_esg_t;
void amni_esg_init(amni_esg_t* e, uint32_t min_ms, uint32_t max_ms);
uint32_t amni_esg_refresh(amni_esg_t* e, uint32_t interval_ms);
#endif
