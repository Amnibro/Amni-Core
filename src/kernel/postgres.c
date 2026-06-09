#include <string.h>
#include "amni_core/postgres.h"
static void amni_pg_cpy(char* d, const char* s, uint32_t cap){
    uint32_t n=0;while(n<cap-1u&&s[n]){d[n]=s[n];n++;}d[n]=0;
}
void amni_pg_init(amni_pg_ctx_t* ctx){if(ctx){memset(ctx,0,sizeof(*ctx));ctx->next_conn=1u;ctx->next_txn=1u;}}
uint32_t amni_pg_connect(amni_pg_ctx_t* ctx, const char* user){
    if(!ctx||!user)return 0u;
    if(!user[0]){ctx->rejected_empty_user++;return 0u;}
    for(uint32_t i=0;i<AMNI_PG_CONN_MAX;i++){
        if(!ctx->conns[i].in_use){
            amni_pg_conn_t* c=&ctx->conns[i];
            memset(c,0,sizeof(*c));
            c->in_use=1u;c->id=ctx->next_conn++;
            amni_pg_cpy(c->user,user,AMNI_PG_USER_MAX);
            ctx->connects++;
            return c->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
static amni_pg_conn_t* amni_pg_find_conn(amni_pg_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_PG_CONN_MAX;i++)if(ctx->conns[i].in_use&&ctx->conns[i].id==id)return &ctx->conns[i];
    return 0;
}
static amni_pg_txn_t* amni_pg_find_txn(amni_pg_ctx_t* ctx, uint32_t id){
    for(uint32_t i=0;i<AMNI_PG_TXN_MAX;i++)if(ctx->txns[i].in_use&&ctx->txns[i].id==id)return &ctx->txns[i];
    return 0;
}
int amni_pg_disconnect(amni_pg_ctx_t* ctx, uint32_t id){
    if(!ctx)return 0;
    amni_pg_conn_t* c=amni_pg_find_conn(ctx,id);
    if(!c){ctx->rejected_unknown++;return 0;}
    c->in_use=0u;ctx->disconnects++;return 1;
}
uint32_t amni_pg_begin(amni_pg_ctx_t* ctx, uint32_t conn_id){
    if(!ctx)return 0u;
    amni_pg_conn_t* c=amni_pg_find_conn(ctx,conn_id);
    if(!c){ctx->rejected_unknown++;return 0u;}
    if(c->txn_id!=0u){ctx->rejected_txn_active++;return 0u;}
    for(uint32_t i=0;i<AMNI_PG_TXN_MAX;i++){
        if(!ctx->txns[i].in_use){
            amni_pg_txn_t* t=&ctx->txns[i];
            memset(t,0,sizeof(*t));
            t->in_use=1u;t->id=ctx->next_txn++;t->conn_id=conn_id;
            c->txn_id=t->id;
            ctx->txn_begins++;
            return t->id;
        }
    }
    ctx->rejected_full++;
    return 0u;
}
int amni_pg_query(amni_pg_ctx_t* ctx, uint32_t conn_id){
    if(!ctx)return 0;
    amni_pg_conn_t* c=amni_pg_find_conn(ctx,conn_id);
    if(!c){ctx->rejected_unknown++;return 0;}
    c->queries++;ctx->queries_total++;return 1;
}
int amni_pg_commit(amni_pg_ctx_t* ctx, uint32_t txn_id){
    if(!ctx)return 0;
    amni_pg_txn_t* t=amni_pg_find_txn(ctx,txn_id);
    if(!t){ctx->rejected_no_txn++;return 0;}
    amni_pg_conn_t* c=amni_pg_find_conn(ctx,t->conn_id);
    if(c)c->txn_id=0u;
    t->committed=1u;t->in_use=0u;ctx->txn_commits++;return 1;
}
int amni_pg_rollback(amni_pg_ctx_t* ctx, uint32_t txn_id){
    if(!ctx)return 0;
    amni_pg_txn_t* t=amni_pg_find_txn(ctx,txn_id);
    if(!t){ctx->rejected_no_txn++;return 0;}
    amni_pg_conn_t* c=amni_pg_find_conn(ctx,t->conn_id);
    if(c)c->txn_id=0u;
    t->in_use=0u;ctx->txn_rollbacks++;return 1;
}
