#include "amni_core/pgvector.h"
static void ampgv_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_pgv_init(amni_pgv_t* p){ p->n_tables=0u; p->inserts=0u; p->rejected_table_missing=0u; }
uint32_t amni_pgv_create_table(amni_pgv_t* p, const char* name){
  if(p->n_tables>=AMNI_PGV_MAX_TABLES) return 0u;
  amni_pgv_table_t* t=&p->tables[p->n_tables++]; ampgv_cp(t->name,name,32u); t->n_rows=0u; return 1u;
}
uint32_t amni_pgv_insert(amni_pgv_t* p, uint32_t tix){
  if(tix>=p->n_tables){ ++p->rejected_table_missing; return 0u; }
  if(p->tables[tix].n_rows>=AMNI_PGV_MAX_ROWS) return 0u;
  ++p->tables[tix].n_rows; ++p->inserts; return 1u;
}
