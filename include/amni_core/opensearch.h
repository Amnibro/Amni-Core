#ifndef AMNI_CORE_OPENSEARCH_H
#define AMNI_CORE_OPENSEARCH_H
#include <stdint.h>
typedef struct { uint32_t min_version; uint32_t max_version; uint32_t accepted; uint32_t rejected_version_incompat; } amni_os_t;
void amni_os_init(amni_os_t*, uint32_t, uint32_t);
uint32_t amni_os_query(amni_os_t*, uint32_t);
#endif
