#include "amni_core/hive.h"
static void amhv_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_hive_init(amni_hive_t* h){ h->n_dbs=0u; h->parts_added=0u; h->rejected_scope_missing=0u; }
uint32_t amni_hive_create_db(amni_hive_t* h, const char* name){
  if(h->n_dbs>=AMNI_HIVE_MAX_DBS) return 0u;
  amni_hive_db_t* d=&h->dbs[h->n_dbs++]; amhv_cp(d->name,name,64u); d->n_tables=0u; return 1u;
}
uint32_t amni_hive_create_table(amni_hive_t* h, uint32_t db, const char* name){
  if(db>=h->n_dbs){ ++h->rejected_scope_missing; return 0u; }
  amni_hive_db_t* d=&h->dbs[db]; if(d->n_tables>=AMNI_HIVE_MAX_TABLES) return 0u;
  amni_hive_table_t* t=&d->tables[d->n_tables++]; amhv_cp(t->name,name,64u); t->n_parts=0u; return 1u;
}
uint32_t amni_hive_add_partition(amni_hive_t* h, uint32_t db, uint32_t tbl){
  if(db>=h->n_dbs){ ++h->rejected_scope_missing; return 0u; }
  amni_hive_db_t* d=&h->dbs[db]; if(tbl>=d->n_tables){ ++h->rejected_scope_missing; return 0u; }
  amni_hive_table_t* t=&d->tables[tbl]; if(t->n_parts>=AMNI_HIVE_MAX_PARTS) return 0u;
  ++t->n_parts; ++h->parts_added; return 1u;
}
