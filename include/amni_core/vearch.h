#ifndef AMNI_CORE_VEARCH_H
#define AMNI_CORE_VEARCH_H
#include <stdint.h>
#define AMNI_VEA_MAX 16u
typedef struct { uint32_t space_id; uint32_t partitions; uint32_t max_partitions; } amni_vea_sp_t;
typedef struct { amni_vea_sp_t s[AMNI_VEA_MAX]; uint32_t n; uint32_t allocated; uint32_t rejected_partitions_exceeded; } amni_vea_t;
void amni_vea_init(amni_vea_t* v);
uint32_t amni_vea_create(amni_vea_t* v, uint32_t space_id, uint32_t max_partitions);
uint32_t amni_vea_alloc(amni_vea_t* v, uint32_t space_id);
#endif
