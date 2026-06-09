#ifndef AMNI_CORE_PGVECTOR_H
#define AMNI_CORE_PGVECTOR_H
#include <stdint.h>
#define AMNI_PGV_MAX_TABLES 8u
#define AMNI_PGV_MAX_ROWS 32u
typedef struct { char name[32]; uint32_t n_rows; } amni_pgv_table_t;
typedef struct { amni_pgv_table_t tables[AMNI_PGV_MAX_TABLES]; uint32_t n_tables; uint32_t inserts; uint32_t rejected_table_missing; } amni_pgv_t;
void amni_pgv_init(amni_pgv_t*);
uint32_t amni_pgv_create_table(amni_pgv_t*, const char*);
uint32_t amni_pgv_insert(amni_pgv_t*, uint32_t);
#endif
