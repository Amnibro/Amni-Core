#ifndef AMNI_CORE_TERMINUSDB_H
#define AMNI_CORE_TERMINUSDB_H
#include <stdint.h>
#define AMNI_TDB_MAX 32u
typedef struct { uint32_t last_commit; uint32_t commits; uint32_t rejected_commit_out_of_order; } amni_tdb_t;
void amni_tdb_init(amni_tdb_t* t);
uint32_t amni_tdb_commit(amni_tdb_t* t, uint32_t seq);
#endif
