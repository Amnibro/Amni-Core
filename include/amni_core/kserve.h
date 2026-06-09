#ifndef AMNI_CORE_KSERVE_H
#define AMNI_CORE_KSERVE_H
#include <stdint.h>
#define AMNI_KSV_MAX 16u
typedef struct { uint32_t svc_id; uint32_t live_rev; } amni_ksv_svc_t;
typedef struct { amni_ksv_svc_t s[AMNI_KSV_MAX]; uint32_t n; uint32_t promoted; uint32_t rejected_rev_regress; } amni_ksv_t;
void amni_ksv_init(amni_ksv_t* k);
uint32_t amni_ksv_deploy(amni_ksv_t* k, uint32_t svc_id, uint32_t initial_rev);
uint32_t amni_ksv_promote(amni_ksv_t* k, uint32_t svc_id, uint32_t new_rev);
#endif
