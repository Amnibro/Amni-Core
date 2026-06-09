#ifndef AMNI_CORE_PULSAR_H
#define AMNI_CORE_PULSAR_H
#include <stdint.h>
#define AMNI_PLS_MAX_TENANTS 8u
typedef struct { uint32_t tenant_id; uint32_t quota; uint32_t used; } amni_pls_tenant_t;
typedef struct { amni_pls_tenant_t tenants[AMNI_PLS_MAX_TENANTS]; uint32_t n_tenants; uint32_t published; uint32_t rejected_quota_exceeded; } amni_pls_t;
void amni_pls_init(amni_pls_t*);
uint32_t amni_pls_provision(amni_pls_t*, uint32_t, uint32_t);
uint32_t amni_pls_publish(amni_pls_t*, uint32_t, uint32_t);
#endif
