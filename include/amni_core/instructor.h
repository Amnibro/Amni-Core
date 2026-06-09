#ifndef AMNI_CORE_INSTRUCTOR_H
#define AMNI_CORE_INSTRUCTOR_H
#include <stdint.h>
#define AMNI_INS_MAX 16u
typedef struct { uint32_t schema_id; uint32_t schema_hash; } amni_ins_schema_t;
typedef struct { amni_ins_schema_t s[AMNI_INS_MAX]; uint32_t n; uint32_t validated; uint32_t rejected_schema_mismatch; } amni_ins_t;
void amni_ins_init(amni_ins_t* i);
uint32_t amni_ins_register(amni_ins_t* i, uint32_t schema_id, uint32_t schema_hash);
uint32_t amni_ins_validate(amni_ins_t* i, uint32_t schema_id, uint32_t observed_hash);
#endif
