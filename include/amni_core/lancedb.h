#ifndef AMNI_CORE_LANCEDB_H
#define AMNI_CORE_LANCEDB_H
#include <stdint.h>
#define AMNI_LDB_MAX_TABLES 8u
#define AMNI_LDB_MAX_ROWS 32u
typedef struct { char name[32]; uint32_t n_cols; uint32_t n_rows; } amni_ldb_table_t;
typedef struct { amni_ldb_table_t tables[AMNI_LDB_MAX_TABLES]; uint32_t n_tables; uint32_t inserts; uint32_t rejected_schema_mismatch; } amni_ldb_t;
void amni_ldb_init(amni_ldb_t*);
uint32_t amni_ldb_create_table(amni_ldb_t*, const char*, uint32_t);
uint32_t amni_ldb_insert(amni_ldb_t*, uint32_t, uint32_t);
#endif
