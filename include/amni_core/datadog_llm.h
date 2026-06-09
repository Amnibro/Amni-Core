#ifndef AMNI_CORE_DATADOG_LLM_H
#define AMNI_CORE_DATADOG_LLM_H
#include <stdint.h>
#define AMNI_DDL_MAX 32u
typedef struct { uint32_t tags[AMNI_DDL_MAX]; uint32_t n; uint32_t cap; uint32_t emitted; uint32_t rejected_cardinality_cap; } amni_ddl_t;
void amni_ddl_init(amni_ddl_t* d, uint32_t cap);
uint32_t amni_ddl_emit(amni_ddl_t* d, uint32_t tag_hash);
#endif
