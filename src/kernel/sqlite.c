#include "amni_core/sqlite.h"
void amni_sql_init(amni_sql_t* s){ s->n_frames=0u; s->last_frame=0u; s->written=0u; s->rejected_wal_out_of_order=0u; }
uint32_t amni_sql_wal_append(amni_sql_t* s, uint32_t frame_no, uint32_t page_id){
  if(s->n_frames>=AMNI_SQL_MAX_FRAMES) return 0u;
  if(frame_no<=s->last_frame){ ++s->rejected_wal_out_of_order; return 0u; }
  s->frames[s->n_frames].frame_no=frame_no; s->frames[s->n_frames].page_id=page_id; ++s->n_frames; s->last_frame=frame_no; ++s->written; return 1u;
}
