#ifndef AMNI_CORE_MYSQL_H
#define AMNI_CORE_MYSQL_H
#include <stdint.h>
#define AMNI_MY_MAX_TABLES 16u
#define AMNI_MY_ENGINE_INNODB 1u
#define AMNI_MY_ENGINE_MYISAM 2u
typedef struct { uint32_t table_id; uint32_t engine; } amni_my_table_t;
typedef struct { amni_my_table_t tables[AMNI_MY_MAX_TABLES]; uint32_t n_tables; uint32_t queries; uint32_t rejected_engine_mismatch; } amni_my_t;
void amni_my_init(amni_my_t*);
uint32_t amni_my_create(amni_my_t*, uint32_t, uint32_t);
uint32_t amni_my_query(amni_my_t*, uint32_t, uint32_t);
#endif
