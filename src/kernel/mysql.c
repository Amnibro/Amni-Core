#include "amni_core/mysql.h"
void amni_my_init(amni_my_t* m){ m->n_tables=0u; m->queries=0u; m->rejected_engine_mismatch=0u; }
uint32_t amni_my_create(amni_my_t* m, uint32_t table_id, uint32_t engine){
  if(m->n_tables>=AMNI_MY_MAX_TABLES) return 0u;
  m->tables[m->n_tables].table_id=table_id; m->tables[m->n_tables].engine=engine; ++m->n_tables; return 1u;
}
uint32_t amni_my_query(amni_my_t* m, uint32_t table_id, uint32_t required_engine){
  for(uint32_t i=0u;i<m->n_tables;++i) if(m->tables[i].table_id==table_id){
    if(m->tables[i].engine!=required_engine){ ++m->rejected_engine_mismatch; return 0u; }
    ++m->queries; return 1u;
  }
  ++m->rejected_engine_mismatch; return 0u;
}
