#ifndef AMNI_CORE_COCKROACH_H
#define AMNI_CORE_COCKROACH_H
#include <stdint.h>
#define AMNI_CRDB_MAX_RANGES 16u
typedef struct { uint32_t range_id; uint32_t leader_node; uint32_t has_leader; } amni_crdb_range_t;
typedef struct { amni_crdb_range_t ranges[AMNI_CRDB_MAX_RANGES]; uint32_t n_ranges; uint32_t writes; uint32_t rejected_leader_absent; } amni_crdb_t;
void amni_crdb_init(amni_crdb_t*);
uint32_t amni_crdb_create_range(amni_crdb_t*, uint32_t);
uint32_t amni_crdb_elect(amni_crdb_t*, uint32_t, uint32_t);
uint32_t amni_crdb_write(amni_crdb_t*, uint32_t);
#endif
