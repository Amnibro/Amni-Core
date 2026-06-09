#ifndef AMNI_CORE_QUESTDB_H
#define AMNI_CORE_QUESTDB_H
#include <stdint.h>
#define AMNI_QDB_MAX 16u
typedef struct { uint32_t part_id; uint32_t t_min; uint32_t t_max; } amni_qdb_part_t;
typedef struct { amni_qdb_part_t p[AMNI_QDB_MAX]; uint32_t n; uint32_t inserted; uint32_t rejected_partition_bound; } amni_qdb_t;
void amni_qdb_init(amni_qdb_t* q);
uint32_t amni_qdb_add(amni_qdb_t* q, uint32_t part_id, uint32_t t_min, uint32_t t_max);
uint32_t amni_qdb_insert(amni_qdb_t* q, uint32_t part_id, uint32_t ts);
#endif
