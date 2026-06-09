#ifndef AMNI_CORE_SQLITE_H
#define AMNI_CORE_SQLITE_H
#include <stdint.h>
#define AMNI_SQL_MAX_FRAMES 32u
typedef struct { uint32_t frame_no; uint32_t page_id; } amni_sql_frame_t;
typedef struct { amni_sql_frame_t frames[AMNI_SQL_MAX_FRAMES]; uint32_t n_frames; uint32_t last_frame; uint32_t written; uint32_t rejected_wal_out_of_order; } amni_sql_t;
void amni_sql_init(amni_sql_t*);
uint32_t amni_sql_wal_append(amni_sql_t*, uint32_t, uint32_t);
#endif
