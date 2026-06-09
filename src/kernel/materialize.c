#include "amni_core/materialize.h"
static amni_mz_view_t* ammz_find(amni_mz_t* m, uint32_t view_id){ for(uint32_t i=0u;i<m->n_views;++i) if(m->views[i].view_id==view_id) return &m->views[i]; return 0; }
void amni_mz_init(amni_mz_t* m, uint32_t window){ m->n_views=0u; m->now=0u; m->freshness_window=window; m->queries=0u; m->rejected_stale_view=0u; }
uint32_t amni_mz_create(amni_mz_t* m, uint32_t view_id){
  if(m->n_views>=AMNI_MZ_MAX_VIEWS) return 0u;
  m->views[m->n_views].view_id=view_id; m->views[m->n_views].last_refresh=m->now; ++m->n_views; return 1u;
}
uint32_t amni_mz_refresh(amni_mz_t* m, uint32_t view_id){ amni_mz_view_t* v=ammz_find(m,view_id); return v?(v->last_refresh=m->now,1u):0u; }
uint32_t amni_mz_query(amni_mz_t* m, uint32_t view_id){
  amni_mz_view_t* v=ammz_find(m,view_id); if(!v) return 0u;
  if(m->now - v->last_refresh > m->freshness_window){ ++m->rejected_stale_view; return 0u; }
  ++m->queries; return 1u;
}
uint32_t amni_mz_advance(amni_mz_t* m, uint32_t dt){ m->now+=dt; return 1u; }
