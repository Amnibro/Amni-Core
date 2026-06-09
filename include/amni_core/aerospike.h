#ifndef AMNI_CORE_AEROSPIKE_H
#define AMNI_CORE_AEROSPIKE_H
#include <stdint.h>
#define AMNI_ASP_MAX_NS 8u
typedef struct { uint32_t ns_id; uint32_t allowed_users; } amni_asp_ns_t;
typedef struct { amni_asp_ns_t namespaces[AMNI_ASP_MAX_NS]; uint32_t n_ns; uint32_t ops; uint32_t rejected_ns_forbidden; } amni_asp_t;
void amni_asp_init(amni_asp_t*);
uint32_t amni_asp_create_ns(amni_asp_t*, uint32_t, uint32_t);
uint32_t amni_asp_op(amni_asp_t*, uint32_t, uint32_t);
#endif
