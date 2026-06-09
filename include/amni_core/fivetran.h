#ifndef AMNI_CORE_FIVETRAN_H
#define AMNI_CORE_FIVETRAN_H
#include <stdint.h>
#define AMNI_FTN_MAX 16u
typedef struct { uint32_t conn_id; uint32_t cursor; } amni_ftn_conn_t;
typedef struct { amni_ftn_conn_t c[AMNI_FTN_MAX]; uint32_t n; uint32_t incrs; uint32_t rejected_cursor_regress; } amni_ftn_t;
void amni_ftn_init(amni_ftn_t* f);
uint32_t amni_ftn_register(amni_ftn_t* f, uint32_t conn_id);
uint32_t amni_ftn_advance(amni_ftn_t* f, uint32_t conn_id, uint32_t new_cursor);
#endif
