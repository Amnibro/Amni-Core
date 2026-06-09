#ifndef AMNI_CORE_POSTGRES_H
#define AMNI_CORE_POSTGRES_H
#include <stdint.h>
#define AMNI_PG_CONN_MAX 8
#define AMNI_PG_TXN_MAX 8
#define AMNI_PG_USER_MAX 24
typedef struct{
    uint32_t in_use;
    uint32_t id;
    char user[AMNI_PG_USER_MAX];
    uint32_t txn_id;
    uint64_t queries;
}amni_pg_conn_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t conn_id;
    uint32_t committed;
}amni_pg_txn_t;
typedef struct{
    amni_pg_conn_t conns[AMNI_PG_CONN_MAX];
    amni_pg_txn_t txns[AMNI_PG_TXN_MAX];
    uint32_t next_conn;
    uint32_t next_txn;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t queries_total;
    uint64_t txn_begins;
    uint64_t txn_commits;
    uint64_t txn_rollbacks;
    uint64_t rejected_empty_user;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
    uint64_t rejected_no_txn;
    uint64_t rejected_txn_active;
}amni_pg_ctx_t;
void amni_pg_init(amni_pg_ctx_t* ctx);
uint32_t amni_pg_connect(amni_pg_ctx_t* ctx, const char* user);
int amni_pg_disconnect(amni_pg_ctx_t* ctx, uint32_t id);
uint32_t amni_pg_begin(amni_pg_ctx_t* ctx, uint32_t conn_id);
int amni_pg_query(amni_pg_ctx_t* ctx, uint32_t conn_id);
int amni_pg_commit(amni_pg_ctx_t* ctx, uint32_t txn_id);
int amni_pg_rollback(amni_pg_ctx_t* ctx, uint32_t txn_id);
#endif
