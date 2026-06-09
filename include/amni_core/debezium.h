#ifndef AMNI_CORE_DEBEZIUM_H
#define AMNI_CORE_DEBEZIUM_H
#include <stdint.h>
#define AMNI_DBZ_MAX_SLOTS 8u
typedef struct { uint32_t slot_id; uint32_t last_offset; } amni_dbz_slot_t;
typedef struct { amni_dbz_slot_t slots[AMNI_DBZ_MAX_SLOTS]; uint32_t n_slots; uint32_t committed; uint32_t rejected_offset_regress; } amni_dbz_t;
void amni_dbz_init(amni_dbz_t*);
uint32_t amni_dbz_open(amni_dbz_t*, uint32_t);
uint32_t amni_dbz_commit(amni_dbz_t*, uint32_t, uint32_t);
#endif
