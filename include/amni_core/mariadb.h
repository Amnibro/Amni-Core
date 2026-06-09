#ifndef AMNI_CORE_MARIADB_H
#define AMNI_CORE_MARIADB_H
#include <stdint.h>
#define AMNI_MDB_DB_MAX 4
#define AMNI_MDB_TABLE_MAX 16
#define AMNI_MDB_CONN_MAX 8
#define AMNI_MDB_NAME_MAX 24
typedef struct{
    uint32_t in_use;
    char name[AMNI_MDB_NAME_MAX];
}amni_mdb_db_t;
typedef struct{
    uint32_t in_use;
    uint32_t db_idx;
    char name[AMNI_MDB_NAME_MAX];
    uint64_t rows;
}amni_mdb_table_t;
typedef struct{
    uint32_t in_use;
    uint32_t id;
    uint32_t db_idx;
    uint64_t stmts;
}amni_mdb_conn_t;
typedef struct{
    amni_mdb_db_t dbs[AMNI_MDB_DB_MAX];
    amni_mdb_table_t tables[AMNI_MDB_TABLE_MAX];
    amni_mdb_conn_t conns[AMNI_MDB_CONN_MAX];
    uint32_t next_conn;
    uint64_t db_creates;
    uint64_t table_creates;
    uint64_t connects;
    uint64_t disconnects;
    uint64_t stmts_total;
    uint64_t rejected_dup_db;
    uint64_t rejected_dup_table;
    uint64_t rejected_no_db;
    uint64_t rejected_full;
    uint64_t rejected_unknown;
}amni_mdb_ctx_t;
void amni_mdb_init(amni_mdb_ctx_t* ctx);
int amni_mdb_create_db(amni_mdb_ctx_t* ctx, const char* name);
int amni_mdb_create_table(amni_mdb_ctx_t* ctx, const char* db, const char* name);
uint32_t amni_mdb_connect(amni_mdb_ctx_t* ctx, const char* db);
int amni_mdb_exec(amni_mdb_ctx_t* ctx, uint32_t id, const char* table, uint64_t rows_added);
int amni_mdb_disconnect(amni_mdb_ctx_t* ctx, uint32_t id);
#endif
