#ifndef AMNI_CORE_BENTOML_H
#define AMNI_CORE_BENTOML_H
#include <stdint.h>
#define AMNI_BML_MAX 16u
typedef struct { uint32_t svc_id; uint32_t min_api; uint32_t max_api; } amni_bml_svc_t;
typedef struct { amni_bml_svc_t s[AMNI_BML_MAX]; uint32_t n; uint32_t invoked; uint32_t rejected_api_incompat; } amni_bml_t;
void amni_bml_init(amni_bml_t* b);
uint32_t amni_bml_deploy(amni_bml_t* b, uint32_t svc_id, uint32_t min_api, uint32_t max_api);
uint32_t amni_bml_invoke(amni_bml_t* b, uint32_t svc_id, uint32_t client_api);
#endif
