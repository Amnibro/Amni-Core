#ifndef AMNI_CORE_HIVE_H
#define AMNI_CORE_HIVE_H
#include <stdint.h>
#define AMNI_HIVE_MAX_DBS 8u
#define AMNI_HIVE_MAX_TABLES 32u
#define AMNI_HIVE_MAX_PARTS 32u
typedef struct { char name[64]; uint32_t n_parts; } amni_hive_table_t;
typedef struct { char name[64]; amni_hive_table_t tables[AMNI_HIVE_MAX_TABLES]; uint32_t n_tables; } amni_hive_db_t;
typedef struct { amni_hive_db_t dbs[AMNI_HIVE_MAX_DBS]; uint32_t n_dbs; uint32_t parts_added; uint32_t rejected_scope_missing; } amni_hive_t;
void amni_hive_init(amni_hive_t*);
uint32_t amni_hive_create_db(amni_hive_t*, const char*);
uint32_t amni_hive_create_table(amni_hive_t*, uint32_t, const char*);
uint32_t amni_hive_add_partition(amni_hive_t*, uint32_t, uint32_t);
#endif
