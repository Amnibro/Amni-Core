#ifndef AMNI_CORE_RADOS_H
#define AMNI_CORE_RADOS_H
#include <stdint.h>
#define AMNI_RDS_MAX 16u
typedef struct { uint32_t obj_id; uint32_t pg_id; } amni_rds_obj_t;
typedef struct { amni_rds_obj_t o[AMNI_RDS_MAX]; uint32_t n; uint32_t placed; uint32_t rejected_pg_mismatch; } amni_rds_t;
void amni_rds_init(amni_rds_t* r);
uint32_t amni_rds_place(amni_rds_t* r, uint32_t obj_id, uint32_t pg_id);
uint32_t amni_rds_locate(amni_rds_t* r, uint32_t obj_id, uint32_t expected_pg);
#endif
