#ifndef AMNI_CORE_KEYDB_H
#define AMNI_CORE_KEYDB_H
#include <stdint.h>
#define AMNI_KDB_MAX_LISTENERS 16u
typedef struct { uint32_t pattern; uint32_t listener_id; } amni_kdb_listener_t;
typedef struct { amni_kdb_listener_t listeners[AMNI_KDB_MAX_LISTENERS]; uint32_t n_listeners; uint32_t notified; uint32_t rejected_listener_missing; } amni_kdb_t;
void amni_kdb_init(amni_kdb_t*);
uint32_t amni_kdb_subscribe(amni_kdb_t*, uint32_t, uint32_t);
uint32_t amni_kdb_notify(amni_kdb_t*, uint32_t);
#endif
