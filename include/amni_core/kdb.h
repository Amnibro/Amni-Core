#ifndef AMNI_CORE_KDB_H
#define AMNI_CORE_KDB_H
#include <stdint.h>
#define AMNI_KXT_MAX 32u
typedef struct { uint32_t tbl_id; uint32_t last_ts; uint32_t rows; } amni_kxt_tbl_t;
typedef struct { amni_kxt_tbl_t t[AMNI_KXT_MAX]; uint32_t n; uint32_t appended; uint32_t rejected_ts_nonmonotonic; } amni_kxt_t;
void amni_kxt_init(amni_kxt_t* k);
uint32_t amni_kxt_open(amni_kxt_t* k, uint32_t tbl_id);
uint32_t amni_kxt_append(amni_kxt_t* k, uint32_t tbl_id, uint32_t ts);
#endif
