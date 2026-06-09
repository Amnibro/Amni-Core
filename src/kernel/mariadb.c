#include <string.h>
#include "amni_core/mariadb.h"
static void amni_mdb_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
static int amni_mdb_eq(const char* a, const char* b){
    uint32_t i=0;while(a[i]&&a[i]==b[i])i++;return a[i]==b[i];
}
void amni_mdb_init(amni_mdb_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_conn=1u;}}
static int amni_mdb_find_db(const amni_mdb_ctx_t* ctx, const char* name){
    for(uint32_t i=0;i<AMNI_MDB_DB_MAX;i++)if(ctx->dbs[i].in_use&&amni_mdb_eq(ctx->dbs[i].name,name))return (int)i;
    return -1;
}
int amni_mdb_create_db(amni_mdb_ctx_t* ctx, const char* name){
    if(!ctx||!name||!name[0])return 0;
    if(amni_mdb_find_db(ctx,name)>=0){ctx->rejected_dup_db++;return 0;}
    for(uint32_t i=0;i<AMNI_MDB_DB_MAX;i++){
        if(!ctx->dbs[i].in_use){
            ctx->dbs[i].in_use=1u;
            amni_mdb_cpy(ctx->dbs[i].name,name,AMNI_MDB_NAME_MAX);
            ctx->db_creates++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
int amni_mdb_create_table(amni_mdb_ctx_t* ctx, const char* db, const char* name){
    if(!ctx||!db||!name||!name[0])return 0;
    int di=amni_mdb_find_db(ctx,db);
    if(di<0){ctx->rejected_no_db++;return 0;}
    for(uint32_t i=0;i<AMNI_MDB_TABLE_MAX;i++)
        if(ctx->tables[i].in_use&&ctx->tables[i].db_idx==(uint32_t)di&&amni_mdb_eq(ctx->tables[i].name,name)){ctx->rejected_dup_table++;return 0;}
    for(uint32_t i=0;i<AMNI_MDB_TABLE_MAX;i++){
        if(!ctx->tables[i].in_use){
            amni_mdb_table_t* t=&ctx->tables[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->db_idx=(uint32_t)di;
            amni_mdb_cpy(t->name,name,AMNI_MDB_NAME_MAX);
            ctx->table_creates++;
            return 1;
        }
    }
    ctx->rejected_full++;
    return 0;
}
uint32_t amni_mdb_connect(amni_mdb_ctx_t* ctx, const char* db){
    if(!ctx||!db)return 0u;
    int di=amni_mdb_find_db(ctx,db);
    if(di<0){ctx->rejected_no_db++;return 0u;}
    for(uint32_t i=0;i<AMNI_MDB_CONN_MAX;i++){
        if(!ctx->conns[i].in_use){
            amni_mdb_conn_t* c=&ctx->conns[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->id=ctx->next_conn++;c->db_idx=(uint32_t)di;
            ctx->connects++;
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_mdb_conn_t* amni_mdb_find_conn(amni_mdb_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_MDB_CONN_MAX;i++)if(ctx->conns[i].in_use&&ctx->conns[i].id==id)return &ctx->conns[i];
    return 0;
}
int amni_mdb_exec(amni_mdb_ctx_t* ctx, uint32_t id, const char* table, uint64_t rows_added){
    if(!ctx||!table)return 0;
    amni_mdb_conn_t* c=amni_mdb_find_conn(ctx,id);
    if(!c){ctx->rejected_unknown++;return 0;}
    for(uint32_t i=0;i<AMNI_MDB_TABLE_MAX;i++){
        if(ctx->tables[i].in_use&&ctx->tables[i].db_idx==c->db_idx&&amni_mdb_eq(ctx->tables[i].name,table)){
            ctx->tables[i].rows+=rows_added;
            c->stmts++;ctx->stmts_total++;return 1;
        }
    }
    ctx->rejected_unknown++;
    return 0;
}
int amni_mdb_disconnect(amni_mdb_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_mdb_conn_t* c=amni_mdb_find_conn(ctx,id);
    if(!c){ctx->rejected_unknown++;return 0;}
    c->in_use=0u;ctx->disconnects++;return 1;
}
