#include "amni_core/lancedb.h"
static void amldb_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_ldb_init(amni_ldb_t* l){ l->n_tables=0u; l->inserts=0u; l->rejected_schema_mismatch=0u; }
uint32_t amni_ldb_create_table(amni_ldb_t* l, const char* name, uint32_t n_cols){
  if(l->n_tables>=AMNI_LDB_MAX_TABLES) return 0u;
  amni_ldb_table_t* t=&l->tables[l->n_tables++]; amldb_cp(t->name,name,32u); t->n_cols=n_cols; t->n_rows=0u; return 1u;
}
uint32_t amni_ldb_insert(amni_ldb_t* l, uint32_t tix, uint32_t n_cols){
  if(tix>=l->n_tables) return 0u; amni_ldb_table_t* t=&l->tables[tix];
  if(n_cols!=t->n_cols){ ++l->rejected_schema_mismatch; return 0u; }
  if(t->n_rows>=AMNI_LDB_MAX_ROWS) return 0u;
  ++t->n_rows; ++l->inserts; return 1u;
}
