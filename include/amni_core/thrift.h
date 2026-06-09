#ifndef AMNI_CORE_THRIFT_H
#define AMNI_CORE_THRIFT_H
#include <stdint.h>
#define AMNI_THRIFT_MAX_SCHEMAS 8u
typedef struct { uint32_t schema_id; uint32_t version; } amni_thrift_schema_t;
typedef struct { amni_thrift_schema_t schemas[AMNI_THRIFT_MAX_SCHEMAS]; uint32_t n_schemas; uint32_t accepted; uint32_t rejected_schema_version; } amni_thrift_t;
void amni_thrift_init(amni_thrift_t*);
uint32_t amni_thrift_register(amni_thrift_t*, uint32_t, uint32_t);
uint32_t amni_thrift_call(amni_thrift_t*, uint32_t, uint32_t);
#endif
