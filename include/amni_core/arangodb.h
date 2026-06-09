#ifndef AMNI_CORE_ARANGODB_H
#define AMNI_CORE_ARANGODB_H
#include <stdint.h>
#define AMNI_ADB_MAX 16u
#define AMNI_ADB_KIND_DOC  1u
#define AMNI_ADB_KIND_EDGE 2u
typedef struct { uint32_t col_id; uint32_t kind; } amni_adb_col_t;
typedef struct { amni_adb_col_t c[AMNI_ADB_MAX]; uint32_t n; uint32_t written; uint32_t rejected_kind_mismatch; } amni_adb_t;
void amni_adb_init(amni_adb_t* a);
uint32_t amni_adb_create(amni_adb_t* a, uint32_t col_id, uint32_t kind);
uint32_t amni_adb_write(amni_adb_t* a, uint32_t col_id, uint32_t kind);
#endif
