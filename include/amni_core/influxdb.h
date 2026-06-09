#ifndef AMNI_CORE_INFLUXDB_H
#define AMNI_CORE_INFLUXDB_H
#include <stdint.h>
#define AMNI_IDB_MAX 16u
typedef struct { uint32_t bucket_id; uint32_t retention; } amni_idb_bucket_t;
typedef struct { amni_idb_bucket_t b[AMNI_IDB_MAX]; uint32_t n; uint32_t written; uint32_t rejected_retention_expired; } amni_idb_t;
void amni_idb_init(amni_idb_t* i);
uint32_t amni_idb_bind(amni_idb_t* i, uint32_t bucket_id, uint32_t retention);
uint32_t amni_idb_write(amni_idb_t* i, uint32_t bucket_id, uint32_t now, uint32_t ts);
#endif
